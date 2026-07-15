// SampleModel module Unit Test
// 근거: docs/design/modules/sample_model.md, docs/requirement/modules/sample_model.md
//
// docs/rule/test.md 규칙에 따라 GTest 기반 TC를 작성하고, _DEBUG(DEBUG build)에서만
// 빌드되도록 조건 처리한다. 구현 파일(SampleModel.cpp)과는 별도 파일로 관리한다.

#ifdef _DEBUG

#include "Model/SampleModel.h"

#include <filesystem>
#include <memory>

#include <gtest/gtest.h>

#include "Persistence/JsonFileRepository.h"

namespace model {
namespace {

using persistence::JsonFileRepository;

// 각 테스트마다 독립된 임시 파일 경로를 사용하고, 테스트 종료 후 정리(cleanup)한다.
class SampleModelTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto testName =
            ::testing::UnitTest::GetInstance()->current_test_info()->name();
        filePath_ = std::filesystem::temp_directory_path() /
                    "SampleOrderSystem_SampleModelTest" /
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

    Sample makeSample(const std::string& id, const std::string& name, int stockQty) {
        Sample sample{};
        sample.id = id;
        sample.name = name;
        sample.avgProductionMinutes = 30.0;
        sample.yieldRate = 0.9;
        sample.stockQty = stockQty;
        return sample;
    }

    std::filesystem::path filePath_;
};

// 요구사항 #2: 신규 시료 등록은 성공(true)해야 한다.
TEST_F(SampleModelTest, RegisterSample_NewId_ReturnsTrueAndStored) {
    SampleModel model(makeRepository());

    EXPECT_TRUE(model.registerSample(makeSample("SMP-001", "Wafer-A", 10)));

    const auto found = model.findById("SMP-001");
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->name, "Wafer-A");
    EXPECT_EQ(found->stockQty, 10);
}

// 요구사항 #2: 동일한 시료 ID가 이미 존재하면 등록을 거부(false)하고, 기존 데이터는 변경되지 않아야 한다.
TEST_F(SampleModelTest, RegisterSample_DuplicateId_ReturnsFalseAndKeepsExisting) {
    SampleModel model(makeRepository());

    ASSERT_TRUE(model.registerSample(makeSample("SMP-001", "Wafer-A", 10)));
    EXPECT_FALSE(model.registerSample(makeSample("SMP-001", "Wafer-B", 999)));

    const auto found = model.findById("SMP-001");
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->name, "Wafer-A");
    EXPECT_EQ(found->stockQty, 10);
}

// 요구사항 #3: 전체 시료 목록 조회.
TEST_F(SampleModelTest, GetAllSamples_ReturnsAllRegisteredSamples) {
    SampleModel model(makeRepository());

    model.registerSample(makeSample("SMP-001", "Wafer-A", 10));
    model.registerSample(makeSample("SMP-002", "Wafer-B", 20));

    const auto all = model.getAllSamples();
    EXPECT_EQ(all.size(), 2u);
}

// 요구사항 #3: 존재하지 않는 ID 조회 시 nullopt.
TEST_F(SampleModelTest, FindById_NonExistentId_ReturnsNullopt) {
    SampleModel model(makeRepository());

    EXPECT_FALSE(model.findById("NO-SUCH-ID").has_value());
}

// 요구사항 #4: 이름 키워드로 검색(대소문자 무시, 부분 일치).
TEST_F(SampleModelTest, SearchByName_MatchesKeywordCaseInsensitive) {
    SampleModel model(makeRepository());

    model.registerSample(makeSample("SMP-001", "Wafer-Alpha", 10));
    model.registerSample(makeSample("SMP-002", "Wafer-Beta", 20));
    model.registerSample(makeSample("SMP-003", "Chip-Gamma", 5));

    const auto result = model.searchByName("wafer");
    EXPECT_EQ(result.size(), 2u);
}

// 요구사항 #4: 일치하는 항목이 없으면 빈 벡터.
TEST_F(SampleModelTest, SearchByName_NoMatch_ReturnsEmptyVector) {
    SampleModel model(makeRepository());

    model.registerSample(makeSample("SMP-001", "Wafer-Alpha", 10));

    EXPECT_TRUE(model.searchByName("nonexistent").empty());
}

// 요구사항 #5: 재고가 충분하면 차감에 성공(true)하고 재고가 갱신되어야 한다.
TEST_F(SampleModelTest, DecreaseStock_SufficientStock_ReturnsTrueAndDecreases) {
    SampleModel model(makeRepository());
    model.registerSample(makeSample("SMP-001", "Wafer-A", 10));

    EXPECT_TRUE(model.decreaseStock("SMP-001", 4));

    const auto found = model.findById("SMP-001");
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->stockQty, 6);
}

// 요구사항 #5: 정확히 재고만큼 차감(경계값)도 성공해야 한다.
TEST_F(SampleModelTest, DecreaseStock_ExactStockAmount_ReturnsTrueAndZeroesStock) {
    SampleModel model(makeRepository());
    model.registerSample(makeSample("SMP-001", "Wafer-A", 10));

    EXPECT_TRUE(model.decreaseStock("SMP-001", 10));

    const auto found = model.findById("SMP-001");
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->stockQty, 0);
}

// 요구사항 #5: 재고 부족 시 false를 반환하고 재고를 변경하지 않아야 한다.
TEST_F(SampleModelTest, DecreaseStock_InsufficientStock_ReturnsFalseAndKeepsStock) {
    SampleModel model(makeRepository());
    model.registerSample(makeSample("SMP-001", "Wafer-A", 5));

    EXPECT_FALSE(model.decreaseStock("SMP-001", 6));

    const auto found = model.findById("SMP-001");
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->stockQty, 5);
}

// 요구사항 #5: 존재하지 않는 ID에 대한 차감은 false.
TEST_F(SampleModelTest, DecreaseStock_NonExistentId_ReturnsFalse) {
    SampleModel model(makeRepository());

    EXPECT_FALSE(model.decreaseStock("NO-SUCH-ID", 1));
}

// 요구사항 #5, constraints.md: 재고 증가는 수율을 재적용하지 않고 qty 전량 반영해야 한다.
TEST_F(SampleModelTest, IncreaseStock_AddsFullQtyWithoutYieldReapplication) {
    SampleModel model(makeRepository());
    model.registerSample(makeSample("SMP-001", "Wafer-A", 10)); // yieldRate = 0.9

    model.increaseStock("SMP-001", 100);

    const auto found = model.findById("SMP-001");
    ASSERT_TRUE(found.has_value());
    // 100 * yieldRate(0.9) = 90이 아니라 100 전량이 반영되어야 한다.
    EXPECT_EQ(found->stockQty, 110);
}

// 요구사항 #5: 존재하지 않는 ID에 대한 재고 증가는 예외 없이 아무 동작도 하지 않는다.
TEST_F(SampleModelTest, IncreaseStock_NonExistentId_DoesNothing) {
    SampleModel model(makeRepository());

    EXPECT_NO_THROW(model.increaseStock("NO-SUCH-ID", 10));
    EXPECT_FALSE(model.findById("NO-SUCH-ID").has_value());
}

// 요구사항 #6: PersistenceInterface(JsonFileRepository)를 통해 저장된 데이터가
// 재실행(다른 SampleModel 인스턴스, 동일 파일) 후에도 유지되어야 한다.
TEST_F(SampleModelTest, DataPersistsAcrossModelInstances) {
    {
        SampleModel model(makeRepository());
        model.registerSample(makeSample("SMP-001", "Wafer-A", 10));
        model.decreaseStock("SMP-001", 3);
    }
    {
        SampleModel reopened(makeRepository());
        const auto found = reopened.findById("SMP-001");
        ASSERT_TRUE(found.has_value());
        EXPECT_EQ(found->name, "Wafer-A");
        EXPECT_EQ(found->stockQty, 7);
    }
}

}  // namespace
}  // namespace model

#endif  // _DEBUG
