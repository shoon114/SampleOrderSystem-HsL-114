// ProductionModel module Unit Test
// 근거: docs/design/modules/production_model.md, docs/requirement/modules/production_model.md,
//       docs/requirement/constraints.md
//
// docs/rule/test.md 규칙에 따라 GTest 기반 TC를 작성하고, _DEBUG(DEBUG build)에서만
// 빌드되도록 조건 처리한다. 구현 파일(ProductionModel.cpp)과는 별도 파일로 관리한다.

#ifdef _DEBUG

#include "Model/ProductionModel.h"

#include <chrono>
#include <filesystem>
#include <memory>

#include <gtest/gtest.h>

#include "Persistence/JsonFileRepository.h"

namespace model {
namespace {

using common::TimePoint;
using persistence::JsonFileRepository;

// 각 테스트마다 독립된 임시 파일 경로를 사용하고, 테스트 종료 후 정리(cleanup)한다.
class ProductionModelTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto testName =
            ::testing::UnitTest::GetInstance()->current_test_info()->name();
        filePath_ = std::filesystem::temp_directory_path() /
                    "SampleOrderSystem_ProductionModelTest" /
                    (std::string("repo_") + testName + ".json");

        std::error_code ec;
        std::filesystem::remove(filePath_, ec);
    }

    void TearDown() override {
        std::error_code ec;
        std::filesystem::remove(filePath_, ec);
        std::filesystem::remove(filePath_.parent_path(), ec);
    }

    std::shared_ptr<JsonFileRepository> makeRepository() {
        return std::make_shared<JsonFileRepository>(filePath_);
    }

    // ProductionModel은 저장 시 완료 예정 시각 등을 밀리초(epoch millis) 단위로 영속화하므로,
    // 재조회한 TimePoint는 밀리초 미만의 정밀도가 유실된다. 테스트에서 다루는 모든 시각은
    // 미리 밀리초 단위로 절삭해 저장/재조회 여부와 무관하게 결정적으로 비교되도록 한다.
    static TimePoint truncateToMillis(TimePoint tp) {
        using namespace std::chrono;
        return time_point_cast<TimePoint::duration>(time_point_cast<milliseconds>(tp));
    }

    static TimePoint baseTime() {
        return truncateToMillis(common::TimeUtil::now());
    }

    static TimePoint addMinutes(TimePoint tp, double minutes) {
        return truncateToMillis(tp + std::chrono::duration_cast<TimePoint::duration>(
                                         std::chrono::duration<double, std::ratio<60>>(minutes)));
    }

    std::filesystem::path filePath_;
};

// ---------------------------------------------------------------------------
// enqueue: shortageQty / ceil(부족분/수율) / 총생산시간 계산 (constraints.md)
// ---------------------------------------------------------------------------

// constraints.md 예시: 수율 0.5, 부족분 10 -> ceil(10/0.5) = 20, 총생산시간 = 평균*20
TEST_F(ProductionModelTest, Enqueue_CalculatesShortageAndActualQtyByYieldRateExample) {
    ProductionModel model(makeRepository());
    const TimePoint now = baseTime();

    model.enqueue("ORD-1", "SMP-001", /*orderedQty=*/10, /*currentStock=*/0,
                  /*yieldRate=*/0.5, /*avgProductionMinutes=*/10.0, now);

    const auto current = model.getCurrentItem();
    ASSERT_TRUE(current.has_value());
    EXPECT_EQ(current->shortageQty, 10);
    EXPECT_EQ(current->actualProductionQty, 20);
    EXPECT_DOUBLE_EQ(current->totalProductionMinutes, 200.0);
}

// 부족분이 수율로 나누어 떨어지지 않는 경우 ceil로 올림 처리되어야 한다.
TEST_F(ProductionModelTest, Enqueue_RoundsUpNonDivisibleShortageByYieldRate) {
    ProductionModel model(makeRepository());
    const TimePoint now = baseTime();

    // 주문 15, 재고 8 -> 부족분 7, 수율 0.9 -> ceil(7/0.9)=8
    model.enqueue("ORD-1", "SMP-001", 15, 8, 0.9, 5.0, now);

    const auto current = model.getCurrentItem();
    ASSERT_TRUE(current.has_value());
    EXPECT_EQ(current->shortageQty, 7);
    EXPECT_EQ(current->actualProductionQty, 8);
    EXPECT_DOUBLE_EQ(current->totalProductionMinutes, 40.0);
}

// 완료 예정 시각 = 시작 시각 + 총 생산 시간(분).
TEST_F(ProductionModelTest, Enqueue_SetsExpectedCompletionAtStartPlusTotalMinutes) {
    ProductionModel model(makeRepository());
    const TimePoint now = baseTime();

    model.enqueue("ORD-1", "SMP-001", 10, 0, 1.0, 30.0, now);

    const auto current = model.getCurrentItem();
    ASSERT_TRUE(current.has_value());
    EXPECT_EQ(current->startedAt, now);
    const auto diff = std::chrono::duration_cast<std::chrono::seconds>(
        current->expectedCompletionAt - current->startedAt);
    EXPECT_EQ(diff.count(), 10 * 30 * 60);  // actualQty(10) * avg(30min) = 300min
}

// ---------------------------------------------------------------------------
// enqueue: 큐가 비어 있으면 즉시 IN PROGRESS, 그렇지 않으면 WAITING
// ---------------------------------------------------------------------------

TEST_F(ProductionModelTest, Enqueue_EmptyQueue_StartsImmediatelyInProgress) {
    ProductionModel model(makeRepository());
    const TimePoint now = baseTime();

    model.enqueue("ORD-1", "SMP-001", 10, 0, 1.0, 10.0, now);

    ASSERT_TRUE(model.getCurrentItem().has_value());
    EXPECT_EQ(model.getCurrentItem()->orderId, "ORD-1");
    EXPECT_TRUE(model.getWaitingQueue().empty());
}

TEST_F(ProductionModelTest, Enqueue_NonEmptyQueue_NewItemGoesToWaiting) {
    ProductionModel model(makeRepository());
    const TimePoint now = baseTime();

    model.enqueue("ORD-1", "SMP-001", 10, 0, 1.0, 10.0, now);
    model.enqueue("ORD-2", "SMP-002", 5, 0, 1.0, 5.0, now);

    ASSERT_TRUE(model.getCurrentItem().has_value());
    EXPECT_EQ(model.getCurrentItem()->orderId, "ORD-1");

    const auto waiting = model.getWaitingQueue();
    ASSERT_EQ(waiting.size(), 1u);
    EXPECT_EQ(waiting.front().orderId, "ORD-2");
}

// ---------------------------------------------------------------------------
// FIFO 순서 보장
// ---------------------------------------------------------------------------

TEST_F(ProductionModelTest, Enqueue_MultipleItems_WaitingQueuePreservesFifoOrder) {
    ProductionModel model(makeRepository());
    const TimePoint now = baseTime();

    model.enqueue("ORD-1", "SMP-001", 10, 0, 1.0, 10.0, now);
    model.enqueue("ORD-2", "SMP-002", 5, 0, 1.0, 5.0, now);
    model.enqueue("ORD-3", "SMP-003", 3, 0, 1.0, 3.0, now);

    const auto waiting = model.getWaitingQueue();
    ASSERT_EQ(waiting.size(), 2u);
    EXPECT_EQ(waiting[0].orderId, "ORD-2");
    EXPECT_EQ(waiting[1].orderId, "ORD-3");
}

TEST_F(ProductionModelTest, CheckAndCompleteProduction_CompletesInFifoOrderAcrossMultipleCalls) {
    ProductionModel model(makeRepository());
    const TimePoint now = baseTime();

    // 각 항목 orderedQty=1, yieldRate=1.0 -> actualProductionQty=1이므로
    // 총 생산시간 = 평균 생산시간(10분)으로 동일하게 설정된다.
    model.enqueue("ORD-1", "SMP-001", 1, 0, 1.0, 10.0, now);  // total=10min
    model.enqueue("ORD-2", "SMP-002", 1, 0, 1.0, 10.0, now);  // total=10min
    model.enqueue("ORD-3", "SMP-003", 1, 0, 1.0, 10.0, now);  // total=10min

    // ORD-1 완료 시각 도달.
    TimePoint t = addMinutes(now, 10.0);
    auto completed1 = model.checkAndCompleteProduction(t);
    ASSERT_EQ(completed1.size(), 1u);
    EXPECT_EQ(completed1.front().orderId, "ORD-1");
    ASSERT_TRUE(model.getCurrentItem().has_value());
    EXPECT_EQ(model.getCurrentItem()->orderId, "ORD-2");

    // ORD-2는 t에서 새로 시작했으므로 완료 시각은 t+10분.
    t = addMinutes(t, 10.0);
    auto completed2 = model.checkAndCompleteProduction(t);
    ASSERT_EQ(completed2.size(), 1u);
    EXPECT_EQ(completed2.front().orderId, "ORD-2");
    ASSERT_TRUE(model.getCurrentItem().has_value());
    EXPECT_EQ(model.getCurrentItem()->orderId, "ORD-3");

    t = addMinutes(t, 10.0);
    auto completed3 = model.checkAndCompleteProduction(t);
    ASSERT_EQ(completed3.size(), 1u);
    EXPECT_EQ(completed3.front().orderId, "ORD-3");
    EXPECT_FALSE(model.getCurrentItem().has_value());
    EXPECT_TRUE(model.getWaitingQueue().empty());
}

// ---------------------------------------------------------------------------
// checkAndCompleteProduction: 완료 예정 시각과의 비교 판정
// ---------------------------------------------------------------------------

TEST_F(ProductionModelTest, CheckAndCompleteProduction_BeforeExpectedCompletion_ReturnsEmpty) {
    ProductionModel model(makeRepository());
    const TimePoint now = baseTime();
    model.enqueue("ORD-1", "SMP-001", 1, 0, 1.0, 10.0, now);  // total=10min

    const auto notYet = addMinutes(now, 5.0);
    const auto completed = model.checkAndCompleteProduction(notYet);

    EXPECT_TRUE(completed.empty());
    ASSERT_TRUE(model.getCurrentItem().has_value());
    EXPECT_EQ(model.getCurrentItem()->orderId, "ORD-1");
}

TEST_F(ProductionModelTest, CheckAndCompleteProduction_ExactlyAtExpectedCompletion_Completes) {
    ProductionModel model(makeRepository());
    const TimePoint now = baseTime();
    model.enqueue("ORD-1", "SMP-001", 1, 0, 1.0, 10.0, now);  // total=10min

    const auto exact = addMinutes(now, 10.0);
    const auto completed = model.checkAndCompleteProduction(exact);

    ASSERT_EQ(completed.size(), 1u);
    EXPECT_EQ(completed.front().orderId, "ORD-1");
}

TEST_F(ProductionModelTest, CheckAndCompleteProduction_LongAfterExpectedCompletion_Completes) {
    ProductionModel model(makeRepository());
    const TimePoint now = baseTime();
    model.enqueue("ORD-1", "SMP-001", 1, 0, 1.0, 10.0, now);  // total=10min

    const auto muchLater = addMinutes(now, 1000.0);
    const auto completed = model.checkAndCompleteProduction(muchLater);

    ASSERT_EQ(completed.size(), 1u);
    EXPECT_EQ(completed.front().orderId, "ORD-1");
}

TEST_F(ProductionModelTest, CheckAndCompleteProduction_EmptyQueue_ReturnsEmpty) {
    ProductionModel model(makeRepository());

    EXPECT_TRUE(model.checkAndCompleteProduction(baseTime()).empty());
}

// 완료 후 다음 대기 항목이 자동으로 IN PROGRESS 상태로 전환되어야 한다.
TEST_F(ProductionModelTest, CheckAndCompleteProduction_StartsNextWaitingItemAutomatically) {
    ProductionModel model(makeRepository());
    const TimePoint now = baseTime();
    model.enqueue("ORD-1", "SMP-001", 1, 0, 1.0, 10.0, now);   // total=10min
    model.enqueue("ORD-2", "SMP-002", 1, 0, 1.0, 5.0, now);    // total=5min

    ASSERT_TRUE(model.getWaitingQueue().size() == 1u);

    const auto t = addMinutes(now, 10.0);
    const auto completed = model.checkAndCompleteProduction(t);
    ASSERT_EQ(completed.size(), 1u);

    const auto current = model.getCurrentItem();
    ASSERT_TRUE(current.has_value());
    EXPECT_EQ(current->orderId, "ORD-2");
    EXPECT_EQ(current->startedAt, t);
    EXPECT_TRUE(model.getWaitingQueue().empty());
}

// ---------------------------------------------------------------------------
// PersistenceInterface(JsonFileRepository)를 통한 저장/조회, 재실행 후 시퀀스 유지
// ---------------------------------------------------------------------------

TEST_F(ProductionModelTest, DataPersistsAcrossModelInstances) {
    const TimePoint now = baseTime();
    {
        ProductionModel model(makeRepository());
        model.enqueue("ORD-1", "SMP-001", 10, 0, 0.5, 10.0, now);
    }
    {
        ProductionModel reopened(makeRepository());
        const auto current = reopened.getCurrentItem();
        ASSERT_TRUE(current.has_value());
        EXPECT_EQ(current->orderId, "ORD-1");
        EXPECT_EQ(current->shortageQty, 10);
        EXPECT_EQ(current->actualProductionQty, 20);
    }
}

// 재시작 후에도 FIFO 시퀀스(등록 순번)가 이어져서, 재시작 이후 새로 등록한 항목이
// 재시작 이전 대기 항목보다 뒤에 위치해야 한다.
TEST_F(ProductionModelTest, SequenceNumberContinuesAfterRestart_PreservingFifoOrder) {
    const TimePoint now = baseTime();
    {
        ProductionModel model(makeRepository());
        model.enqueue("ORD-1", "SMP-001", 10, 0, 1.0, 10.0, now);  // in progress
        model.enqueue("ORD-2", "SMP-002", 5, 0, 1.0, 5.0, now);    // waiting, seq 1
    }
    {
        ProductionModel reopened(makeRepository());
        reopened.enqueue("ORD-3", "SMP-003", 3, 0, 1.0, 3.0, now);  // waiting, should get seq 2

        const auto waiting = reopened.getWaitingQueue();
        ASSERT_EQ(waiting.size(), 2u);
        EXPECT_EQ(waiting[0].orderId, "ORD-2");
        EXPECT_EQ(waiting[1].orderId, "ORD-3");
    }
}

}  // namespace
}  // namespace model

#endif  // _DEBUG
