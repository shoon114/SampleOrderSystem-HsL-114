// ApprovalController module Unit Test
// 근거: docs/design/modules/approval_controller.md, docs/requirement/modules/approval_controller.md,
//       docs/requirement/constraints.md
//
// docs/rule/test.md 규칙에 따라 GTest 기반 TC를 작성하고, _DEBUG(DEBUG build)에서만
// 빌드되도록 조건 처리한다. 구현 파일(ApprovalController.cpp)과는 별도 파일로 관리한다.

#ifdef _DEBUG

#include "Controller/ApprovalController.h"

#include <filesystem>
#include <memory>

#include <gtest/gtest.h>

#include "Model/OrderModel.h"
#include "Model/ProductionModel.h"
#include "Model/SampleModel.h"
#include "Persistence/JsonFileRepository.h"

namespace controller {
namespace {

using persistence::JsonFileRepository;

class ApprovalControllerTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto testName =
            ::testing::UnitTest::GetInstance()->current_test_info()->name();
        const auto dir = std::filesystem::temp_directory_path() /
                          "SampleOrderSystem_ApprovalControllerTest";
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

    static model::Sample makeSample(const std::string& id, int stockQty, double yieldRate = 0.5) {
        model::Sample sample{};
        sample.id = id;
        sample.name = "Wafer-A";
        sample.avgProductionMinutes = 10.0;
        sample.yieldRate = yieldRate;
        sample.stockQty = stockQty;
        return sample;
    }

    std::filesystem::path sampleFilePath_;
    std::filesystem::path orderFilePath_;
    std::filesystem::path productionFilePath_;
};

// 요구사항 #1: RESERVED 상태 주문 목록만 조회되어야 한다.
TEST_F(ApprovalControllerTest, GetPendingOrders_ReturnsOnlyReservedOrders) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    auto productionModel = makeProductionModel();
    ApprovalController controller(orderModel, sampleModel, productionModel);

    sampleModel->registerSample(makeSample("SMP-001", 100));
    const auto reservedId = orderModel->createOrder("SMP-001", "A", 5);
    const auto rejectedId = orderModel->createOrder("SMP-001", "B", 5);
    orderModel->reject(rejectedId);

    const auto pending = controller.getPendingOrders();
    ASSERT_EQ(pending.size(), 1u);
    EXPECT_EQ(pending.front().orderId, reservedId);
}

// 요구사항 #2: 재고가 충분하면 재고를 차감하고 주문을 CONFIRMED로 전환해야 한다.
TEST_F(ApprovalControllerTest, Approve_SufficientStock_DecreasesStockAndConfirmsOrder) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    auto productionModel = makeProductionModel();
    ApprovalController controller(orderModel, sampleModel, productionModel);

    sampleModel->registerSample(makeSample("SMP-001", 10));
    const auto orderId = orderModel->createOrder("SMP-001", "A", 5);

    const auto result = controller.approve(orderId);

    ASSERT_TRUE(result.success);
    EXPECT_EQ(result.resultingStatus, common::OrderStatus::Confirmed);

    const auto sample = sampleModel->findById("SMP-001");
    ASSERT_TRUE(sample.has_value());
    EXPECT_EQ(sample->stockQty, 5);

    const auto order = orderModel->findById(orderId);
    ASSERT_TRUE(order.has_value());
    EXPECT_EQ(order->status, common::OrderStatus::Confirmed);

    // 재고 충분 분기에서는 생산 큐에 아무 항목도 등록되지 않아야 한다.
    EXPECT_FALSE(productionModel->getCurrentItem().has_value());
}

// 재고와 주문 수량이 정확히 일치하는 경계 케이스도 재고 충분으로 처리되어야 한다.
TEST_F(ApprovalControllerTest, Approve_StockExactlyMatchesQuantity_TreatedAsSufficient) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    auto productionModel = makeProductionModel();
    ApprovalController controller(orderModel, sampleModel, productionModel);

    sampleModel->registerSample(makeSample("SMP-001", 5));
    const auto orderId = orderModel->createOrder("SMP-001", "A", 5);

    const auto result = controller.approve(orderId);

    ASSERT_TRUE(result.success);
    EXPECT_EQ(result.resultingStatus, common::OrderStatus::Confirmed);
    EXPECT_EQ(sampleModel->findById("SMP-001")->stockQty, 0);
}

// 요구사항 #2: 재고가 부족하면 ProductionModel에 생산 항목을 등록하고 주문을 PRODUCING으로 전환해야 한다.
TEST_F(ApprovalControllerTest, Approve_InsufficientStock_EnqueuesProductionAndSetsProducing) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    auto productionModel = makeProductionModel();
    ApprovalController controller(orderModel, sampleModel, productionModel);

    // 재고 2, 주문 10, 수율 0.5 -> 부족분 8, ceil(8/0.5)=16
    sampleModel->registerSample(makeSample("SMP-001", 2, 0.5));
    const auto orderId = orderModel->createOrder("SMP-001", "A", 10);

    const auto result = controller.approve(orderId);

    ASSERT_TRUE(result.success);
    EXPECT_EQ(result.resultingStatus, common::OrderStatus::Producing);

    const auto order = orderModel->findById(orderId);
    ASSERT_TRUE(order.has_value());
    EXPECT_EQ(order->status, common::OrderStatus::Producing);

    // 재고 부족 분기에서는 SampleModel 재고가 차감되지 않아야 한다.
    const auto sample = sampleModel->findById("SMP-001");
    ASSERT_TRUE(sample.has_value());
    EXPECT_EQ(sample->stockQty, 2);

    const auto current = productionModel->getCurrentItem();
    ASSERT_TRUE(current.has_value());
    EXPECT_EQ(current->orderId, orderId);
    EXPECT_EQ(current->sampleId, "SMP-001");
    EXPECT_EQ(current->shortageQty, 8);
    EXPECT_EQ(current->actualProductionQty, 16);
}

// 요구사항 #4: 존재하지 않는 주문 ID에 대한 승인은 실패하고 아무 Model도 변경되지 않아야 한다.
TEST_F(ApprovalControllerTest, Approve_NonExistentOrderId_FailsWithoutModelChanges) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    auto productionModel = makeProductionModel();
    ApprovalController controller(orderModel, sampleModel, productionModel);

    sampleModel->registerSample(makeSample("SMP-001", 10));

    const auto result = controller.approve("NO-SUCH-ORDER");

    EXPECT_FALSE(result.success);
    EXPECT_FALSE(result.errorMessage.empty());
    EXPECT_EQ(sampleModel->findById("SMP-001")->stockQty, 10);
    EXPECT_FALSE(productionModel->getCurrentItem().has_value());
}

// 요구사항 #4: RESERVED가 아닌 주문(예: 이미 CONFIRMED)에 대한 승인은 실패하고 상태가 변경되지 않아야 한다.
TEST_F(ApprovalControllerTest, Approve_NonReservedOrder_FailsWithoutStateChange) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    auto productionModel = makeProductionModel();
    ApprovalController controller(orderModel, sampleModel, productionModel);

    sampleModel->registerSample(makeSample("SMP-001", 10));
    const auto orderId = orderModel->createOrder("SMP-001", "A", 5);
    ASSERT_TRUE(orderModel->approveConfirmed(orderId));  // 이미 CONFIRMED로 전환됨.

    const int stockBefore = sampleModel->findById("SMP-001")->stockQty;

    const auto result = controller.approve(orderId);

    EXPECT_FALSE(result.success);
    EXPECT_FALSE(result.errorMessage.empty());

    const auto order = orderModel->findById(orderId);
    ASSERT_TRUE(order.has_value());
    EXPECT_EQ(order->status, common::OrderStatus::Confirmed);
    EXPECT_EQ(sampleModel->findById("SMP-001")->stockQty, stockBefore);
}

// 요구사항 #3: RESERVED 주문에 대한 거절은 성공하고 REJECTED로 전환되어야 한다.
TEST_F(ApprovalControllerTest, Reject_ReservedOrder_Succeeds) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    auto productionModel = makeProductionModel();
    ApprovalController controller(orderModel, sampleModel, productionModel);

    sampleModel->registerSample(makeSample("SMP-001", 10));
    const auto orderId = orderModel->createOrder("SMP-001", "A", 5);

    EXPECT_TRUE(controller.reject(orderId));

    const auto order = orderModel->findById(orderId);
    ASSERT_TRUE(order.has_value());
    EXPECT_EQ(order->status, common::OrderStatus::Rejected);
}

// 요구사항 #4: RESERVED가 아닌 주문에 대한 거절은 실패해야 한다.
TEST_F(ApprovalControllerTest, Reject_NonReservedOrder_Fails) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    auto productionModel = makeProductionModel();
    ApprovalController controller(orderModel, sampleModel, productionModel);

    sampleModel->registerSample(makeSample("SMP-001", 10));
    const auto orderId = orderModel->createOrder("SMP-001", "A", 5);
    ASSERT_TRUE(orderModel->approveConfirmed(orderId));

    EXPECT_FALSE(controller.reject(orderId));
}

// 존재하지 않는 주문 ID에 대한 거절은 실패해야 한다.
TEST_F(ApprovalControllerTest, Reject_NonExistentOrderId_Fails) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    auto productionModel = makeProductionModel();
    ApprovalController controller(orderModel, sampleModel, productionModel);

    EXPECT_FALSE(controller.reject("NO-SUCH-ORDER"));
}

}  // namespace
}  // namespace controller

#endif  // _DEBUG
