// MonitoringController module Unit Test
// 근거: docs/design/modules/monitoring_controller.md, docs/requirement/modules/monitoring_controller.md
//
// docs/rule/test.md 규칙에 따라 GTest 기반 TC를 작성하고, _DEBUG(DEBUG build)에서만
// 빌드되도록 조건 처리한다. 구현 파일(MonitoringController.cpp)과는 별도 파일로 관리한다.

#ifdef _DEBUG

#include "Controller/MonitoringController.h"

#include <filesystem>
#include <memory>

#include <gtest/gtest.h>

#include "Model/OrderModel.h"
#include "Model/SampleModel.h"
#include "Persistence/JsonFileRepository.h"

namespace controller {
namespace {

using persistence::JsonFileRepository;

class MonitoringControllerTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto testName =
            ::testing::UnitTest::GetInstance()->current_test_info()->name();
        const auto dir = std::filesystem::temp_directory_path() /
                          "SampleOrderSystem_MonitoringControllerTest";
        sampleFilePath_ = dir / (std::string("sample_") + testName + ".json");
        orderFilePath_ = dir / (std::string("order_") + testName + ".json");

        std::error_code ec;
        std::filesystem::remove(sampleFilePath_, ec);
        std::filesystem::remove(orderFilePath_, ec);
    }

    void TearDown() override {
        std::error_code ec;
        std::filesystem::remove(sampleFilePath_, ec);
        std::filesystem::remove(orderFilePath_, ec);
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

    static model::Sample makeSample(const std::string& id, int stockQty) {
        model::Sample sample{};
        sample.id = id;
        sample.name = "Wafer-A";
        sample.avgProductionMinutes = 30.0;
        sample.yieldRate = 0.9;
        sample.stockQty = stockQty;
        return sample;
    }

    std::filesystem::path sampleFilePath_;
    std::filesystem::path orderFilePath_;
};

// 요구사항 #1: 상태별 건수를 정확히 집계해야 하며 REJECTED는 집계에서 제외해야 한다.
TEST_F(MonitoringControllerTest, GetOrderStatusCount_ExcludesRejectedAndCountsOtherStatuses) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    MonitoringController controller(orderModel, sampleModel);

    const auto reservedId = orderModel->createOrder("SMP-001", "A", 1);
    const auto rejectedId = orderModel->createOrder("SMP-001", "B", 1);
    const auto confirmedId = orderModel->createOrder("SMP-001", "C", 1);
    const auto producingId = orderModel->createOrder("SMP-001", "D", 1);
    const auto releaseId = orderModel->createOrder("SMP-001", "E", 1);

    orderModel->reject(rejectedId);
    orderModel->approveConfirmed(confirmedId);
    orderModel->approveProducing(producingId);
    orderModel->approveConfirmed(releaseId);
    orderModel->release(releaseId);

    const auto count = controller.getOrderStatusCount();

    EXPECT_EQ(count.reserved, 1);
    EXPECT_EQ(count.confirmed, 1);
    EXPECT_EQ(count.producing, 1);
    EXPECT_EQ(count.release, 1);
    // rejectedId는 어떤 카운트에도 포함되지 않는다(전체 5건 중 REJECTED 1건 제외 = 4건 집계).
    EXPECT_EQ(count.reserved + count.confirmed + count.producing + count.release, 4);
    (void)reservedId;
}

// 요구사항 #1: 주문이 없으면 모든 카운트가 0이어야 한다.
TEST_F(MonitoringControllerTest, GetOrderStatusCount_NoOrders_AllZero) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    MonitoringController controller(orderModel, sampleModel);

    const auto count = controller.getOrderStatusCount();

    EXPECT_EQ(count.reserved, 0);
    EXPECT_EQ(count.confirmed, 0);
    EXPECT_EQ(count.producing, 0);
    EXPECT_EQ(count.release, 0);
}

// 요구사항 #2: 재고 > 총 주문 수량이면 Sufficient(여유)여야 한다.
TEST_F(MonitoringControllerTest, GetStockStatus_StockGreaterThanOrderedQty_Sufficient) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    MonitoringController controller(orderModel, sampleModel);

    sampleModel->registerSample(makeSample("SMP-001", 10));
    orderModel->createOrder("SMP-001", "A", 5);

    const auto status = controller.getStockStatus();
    ASSERT_EQ(status.size(), 1u);
    EXPECT_EQ(status.front().currentStock, 10);
    EXPECT_EQ(status.front().totalOrderedQty, 5);
    EXPECT_EQ(status.front().level, StockLevel::Sufficient);
}

// 경계 케이스: 재고 == 총 주문 수량인 경우, 실제 구현(MonitoringController.cpp)은
// "고갈이 아니고 부족(재고 < 총수량)도 아니므로" Sufficient(여유)로 판정한다.
TEST_F(MonitoringControllerTest, GetStockStatus_StockEqualsOrderedQty_Sufficient) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    MonitoringController controller(orderModel, sampleModel);

    sampleModel->registerSample(makeSample("SMP-001", 5));
    orderModel->createOrder("SMP-001", "A", 5);

    const auto status = controller.getStockStatus();
    ASSERT_EQ(status.size(), 1u);
    EXPECT_EQ(status.front().currentStock, 5);
    EXPECT_EQ(status.front().totalOrderedQty, 5);
    EXPECT_EQ(status.front().level, StockLevel::Sufficient);
}

// 요구사항 #2: 재고 < 총 주문 수량이고 재고가 0이 아니면 Shortage(부족)여야 한다.
TEST_F(MonitoringControllerTest, GetStockStatus_StockLessThanOrderedQty_Shortage) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    MonitoringController controller(orderModel, sampleModel);

    sampleModel->registerSample(makeSample("SMP-001", 3));
    orderModel->createOrder("SMP-001", "A", 5);

    const auto status = controller.getStockStatus();
    ASSERT_EQ(status.size(), 1u);
    EXPECT_EQ(status.front().level, StockLevel::Shortage);
}

// 요구사항 #2: 재고가 0이면 Depleted(고갈)여야 한다(주문 존재 여부와 무관).
TEST_F(MonitoringControllerTest, GetStockStatus_ZeroStock_Depleted) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    MonitoringController controller(orderModel, sampleModel);

    sampleModel->registerSample(makeSample("SMP-001", 0));
    orderModel->createOrder("SMP-001", "A", 5);

    const auto status = controller.getStockStatus();
    ASSERT_EQ(status.size(), 1u);
    EXPECT_EQ(status.front().level, StockLevel::Depleted);
}

// 요구사항 #2: 재고가 0이고 주문도 없으면 Depleted(고갈)여야 한다.
TEST_F(MonitoringControllerTest, GetStockStatus_ZeroStockNoOrders_Depleted) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    MonitoringController controller(orderModel, sampleModel);

    sampleModel->registerSample(makeSample("SMP-001", 0));

    const auto status = controller.getStockStatus();
    ASSERT_EQ(status.size(), 1u);
    EXPECT_EQ(status.front().totalOrderedQty, 0);
    EXPECT_EQ(status.front().level, StockLevel::Depleted);
}

// 요구사항 #2: 여러 시료에 대한 주문 수량 합산이 각 시료별로 올바르게 계산되어야 한다.
TEST_F(MonitoringControllerTest, GetStockStatus_MultipleOrdersForSameSample_SumsQuantities) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    MonitoringController controller(orderModel, sampleModel);

    sampleModel->registerSample(makeSample("SMP-001", 10));
    orderModel->createOrder("SMP-001", "A", 3);
    orderModel->createOrder("SMP-001", "B", 4);

    const auto status = controller.getStockStatus();
    ASSERT_EQ(status.size(), 1u);
    EXPECT_EQ(status.front().totalOrderedQty, 7);
    EXPECT_EQ(status.front().level, StockLevel::Sufficient);
}

}  // namespace
}  // namespace controller

#endif  // _DEBUG
