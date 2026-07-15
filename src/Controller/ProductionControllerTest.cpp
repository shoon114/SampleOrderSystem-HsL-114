// ProductionController module Unit Test
// 근거: docs/design/modules/production_controller.md, docs/requirement/modules/production_controller.md,
//       docs/requirement/constraints.md
//
// docs/rule/test.md 규칙에 따라 GTest 기반 TC를 작성하고, _DEBUG(DEBUG build)에서만
// 빌드되도록 조건 처리한다. 구현 파일(ProductionController.cpp)과는 별도 파일로 관리한다.
//
// ProductionController::getStatus()는 내부적으로 common::TimeUtil::now()(실제 wall-clock)를
// 사용하므로, 완료 판정을 검증하는 TC는 평균 생산시간을 극히 짧게 설정한 뒤 실제로 짧게
// 대기(sleep)하여 완료 시각을 지나도록 한다. 반대로 완료 전 상태를 검증하는 TC는 평균
// 생산시간을 충분히 길게 설정해 테스트 실행 시간 내에는 완료되지 않도록 한다.

#ifdef _DEBUG

#include "Controller/ProductionController.h"

#include <chrono>
#include <filesystem>
#include <memory>
#include <thread>

#include <gtest/gtest.h>

#include "Model/OrderModel.h"
#include "Model/ProductionModel.h"
#include "Model/SampleModel.h"
#include "Persistence/JsonFileRepository.h"

namespace controller {
namespace {

using persistence::JsonFileRepository;

class ProductionControllerTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto testName =
            ::testing::UnitTest::GetInstance()->current_test_info()->name();
        const auto dir = std::filesystem::temp_directory_path() /
                          "SampleOrderSystem_ProductionControllerTest";
        sampleFilePath_ = dir / (std::string("sample_") + testName + ".json");
        orderFilePath_ = dir / (std::string("order_") + testName + ".json");
        productionFilePath_ = dir / (std::string("production_") + testName + ".json");

        std::error_code ec;
        std::filesystem::remove(sampleFilePath_, ec);
        std::filesystem::remove(orderFilePath_, ec);
        std::filesystem::remove(productionFilePath_, ec);
    }

    void TearDown() override {
        std::error_code ec;
        std::filesystem::remove(sampleFilePath_, ec);
        std::filesystem::remove(orderFilePath_, ec);
        std::filesystem::remove(productionFilePath_, ec);
        std::filesystem::remove(sampleFilePath_.parent_path(), ec);
    }

    std::shared_ptr<model::SampleModel> makeSampleModel() {
        return std::make_shared<model::SampleModel>(
            std::make_shared<JsonFileRepository>(sampleFilePath_));
    }

    std::shared_ptr<model::OrderModel> makeOrderModel() {
        return std::make_shared<model::OrderModel>(
            std::make_shared<JsonFileRepository>(orderFilePath_));
    }

    std::shared_ptr<model::ProductionModel> makeProductionModel() {
        return std::make_shared<model::ProductionModel>(
            std::make_shared<JsonFileRepository>(productionFilePath_));
    }

    static model::Sample makeSample(const std::string& id, int stockQty, double yieldRate = 1.0) {
        model::Sample sample{};
        sample.id = id;
        sample.name = "Wafer-A";
        sample.avgProductionMinutes = 10.0;
        sample.yieldRate = yieldRate;
        sample.stockQty = stockQty;
        return sample;
    }

    // 생산이 이미 완료되어 있어야 하는 TC를 위한 헬퍼: 평균 생산시간을 극히 짧게 설정하고,
    // enqueue 이후 충분히 대기(sleep)해 완료 예정 시각을 실제로 지나도록 한다.
    static void waitForLikelyCompletion() {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    std::filesystem::path sampleFilePath_;
    std::filesystem::path orderFilePath_;
    std::filesystem::path productionFilePath_;
};

// 요구사항 #1, #2: 완료 예정 시각 이전에는 완료 처리되지 않고 진행 중 항목 그대로 유지되어야 한다.
TEST_F(ProductionControllerTest, GetStatus_BeforeCompletionTime_KeepsProducingAndDoesNotChangeModels) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    auto productionModel = makeProductionModel();
    ProductionController controller(productionModel, orderModel, sampleModel);

    sampleModel->registerSample(makeSample("SMP-001", 0));
    const auto orderId = orderModel->createOrder("SMP-001", "A", 10);
    ASSERT_TRUE(orderModel->approveProducing(orderId));

    // 평균 생산시간을 매우 길게 설정해(1e6분) 테스트 실행 중 완료되지 않도록 한다.
    productionModel->enqueue(orderId, "SMP-001", 10, 0, 1.0, 1'000'000.0, common::TimeUtil::now());

    const auto view = controller.getStatus();

    ASSERT_TRUE(view.currentItem.has_value());
    EXPECT_EQ(view.currentItem->orderId, orderId);

    const auto order = orderModel->findById(orderId);
    ASSERT_TRUE(order.has_value());
    EXPECT_EQ(order->status, common::OrderStatus::Producing);

    EXPECT_EQ(sampleModel->findById("SMP-001")->stockQty, 0);
}

// 요구사항 #4: 완료 판정 시 OrderModel PRODUCING->CONFIRMED 전환 및 SampleModel 재고 반영(수율 미재적용)이 이루어져야 한다.
TEST_F(ProductionControllerTest, GetStatus_AfterCompletionTime_ConfirmsOrderAndIncreasesStockWithoutYield) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    auto productionModel = makeProductionModel();
    ProductionController controller(productionModel, orderModel, sampleModel);

    // 시료 등록: 수율 0.5 (재고 반영 시 재적용되지 않아야 함을 확인하기 위함)
    sampleModel->registerSample(makeSample("SMP-001", 0, 0.5));
    const auto orderId = orderModel->createOrder("SMP-001", "A", 10);
    ASSERT_TRUE(orderModel->approveProducing(orderId));

    // 부족분 10, 수율 0.5 -> 실생산량 ceil(10/0.5)=20. 평균 생산시간을 극히 짧게 설정.
    productionModel->enqueue(orderId, "SMP-001", 10, 0, 0.5, 0.0000001, common::TimeUtil::now());

    waitForLikelyCompletion();

    const auto view = controller.getStatus();

    EXPECT_FALSE(view.currentItem.has_value());
    EXPECT_TRUE(view.waitingQueue.empty());

    const auto order = orderModel->findById(orderId);
    ASSERT_TRUE(order.has_value());
    EXPECT_EQ(order->status, common::OrderStatus::Confirmed);

    // 실생산량 20 전량이 반영되어야 한다(20 * 0.5 = 10이 아님).
    const auto sample = sampleModel->findById("SMP-001");
    ASSERT_TRUE(sample.has_value());
    EXPECT_EQ(sample->stockQty, 20);
}

// 요구사항 #3, #4: 완료 후 대기 큐의 다음 항목이 FIFO 순서로 진행되어야 한다.
TEST_F(ProductionControllerTest, GetStatus_AfterCompletion_StartsNextWaitingItemInFifoOrder) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    auto productionModel = makeProductionModel();
    ProductionController controller(productionModel, orderModel, sampleModel);

    sampleModel->registerSample(makeSample("SMP-001", 0, 1.0));
    sampleModel->registerSample(makeSample("SMP-002", 0, 1.0));

    const auto orderId1 = orderModel->createOrder("SMP-001", "A", 5);
    const auto orderId2 = orderModel->createOrder("SMP-002", "B", 3);
    ASSERT_TRUE(orderModel->approveProducing(orderId1));
    ASSERT_TRUE(orderModel->approveProducing(orderId2));

    const auto now = common::TimeUtil::now();
    productionModel->enqueue(orderId1, "SMP-001", 5, 0, 1.0, 0.0000001, now);   // in progress
    productionModel->enqueue(orderId2, "SMP-002", 3, 0, 1.0, 0.0000001, now);   // waiting

    ASSERT_EQ(productionModel->getWaitingQueue().size(), 1u);

    waitForLikelyCompletion();

    const auto view = controller.getStatus();

    // ORD-1이 완료되어 CONFIRMED로 전환되고, ORD-2가 진행 중으로 전환되어야 한다.
    const auto order1 = orderModel->findById(orderId1);
    ASSERT_TRUE(order1.has_value());
    EXPECT_EQ(order1->status, common::OrderStatus::Confirmed);

    ASSERT_TRUE(view.currentItem.has_value());
    EXPECT_EQ(view.currentItem->orderId, orderId2);

    const auto order2 = orderModel->findById(orderId2);
    ASSERT_TRUE(order2.has_value());
    // ORD-2는 방금 진행 시작되었으므로 이 시점에는 아직 PRODUCING 상태여야 한다.
    EXPECT_EQ(order2->status, common::OrderStatus::Producing);
}

// 대기 큐/진행 중 항목이 없으면 getStatus는 currentItem이 비어 있고 waitingQueue도 비어 있어야 한다.
TEST_F(ProductionControllerTest, GetStatus_EmptyQueue_ReturnsEmptyStatus) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    auto productionModel = makeProductionModel();
    ProductionController controller(productionModel, orderModel, sampleModel);

    const auto view = controller.getStatus();

    EXPECT_FALSE(view.currentItem.has_value());
    EXPECT_TRUE(view.waitingQueue.empty());
}

}  // namespace
}  // namespace controller

#endif  // _DEBUG
