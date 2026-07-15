// Cross-module Integration Scenario Test (ApprovalController + ProductionController +
// ShipmentController)
// 근거: docs/implement/plan.md "Phase 3" 절 — Group B(ApprovalController, ProductionController)는
//       cross-module 로직이 핵심이므로 여러 Model에 걸친 통합 시나리오를 검증해야 한다.
//
// 시나리오: 재고 부족으로 승인(PRODUCING 전환 + 생산 큐 등록)
//           -> ProductionController::getStatus로 생산 완료 처리(CONFIRMED 전환 + 재고 반영)
//           -> ShipmentController::release로 출고(RELEASE 전환)
//
// docs/rule/test.md 규칙에 따라 GTest 기반 TC를 작성하고, _DEBUG(DEBUG build)에서만
// 빌드되도록 조건 처리한다.

#ifdef _DEBUG

#include <chrono>
#include <filesystem>
#include <memory>
#include <thread>

#include <gtest/gtest.h>

#include "Controller/ApprovalController.h"
#include "Controller/ProductionController.h"
#include "Controller/ShipmentController.h"
#include "Model/OrderModel.h"
#include "Model/ProductionModel.h"
#include "Model/SampleModel.h"
#include "Persistence/JsonFileRepository.h"

namespace controller {
namespace {

using persistence::JsonFileRepository;

class IntegrationScenarioTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto testName =
            ::testing::UnitTest::GetInstance()->current_test_info()->name();
        const auto dir = std::filesystem::temp_directory_path() /
                          "SampleOrderSystem_IntegrationScenarioTest";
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

    static model::Sample makeSample(const std::string& id, int stockQty, double yieldRate) {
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

TEST_F(IntegrationScenarioTest,
       InsufficientStockApproval_ThenProductionCompletion_ThenShipmentRelease_FullFlowSucceeds) {
    // 동일한 Model 인스턴스를 세 Controller가 공유한다.
    auto sampleModel = std::make_shared<model::SampleModel>(
        std::make_shared<JsonFileRepository>(sampleFilePath_));
    auto orderModel = std::make_shared<model::OrderModel>(
        std::make_shared<JsonFileRepository>(orderFilePath_));
    auto productionModel = std::make_shared<model::ProductionModel>(
        std::make_shared<JsonFileRepository>(productionFilePath_));

    ApprovalController approvalController(orderModel, sampleModel, productionModel);
    ProductionController productionController(productionModel, orderModel, sampleModel);
    ShipmentController shipmentController(orderModel);

    // 시료 등록: 재고 2, 수율 0.5. 극히 짧은 평균 생산시간으로 완료 판정을 신속히 검증한다.
    model::Sample sample = makeSample("SMP-001", 2, 0.5);
    sample.avgProductionMinutes = 0.0000001;
    ASSERT_TRUE(sampleModel->registerSample(sample));

    // 1단계: 주문 생성 (RESERVED). 수량 10 > 재고 2 이므로 이후 승인 단계에서 재고 부족으로 처리된다.
    const auto orderId = orderModel->createOrder("SMP-001", "Customer-A", 10);
    ASSERT_TRUE(orderModel->findById(orderId).has_value());
    ASSERT_EQ(orderModel->findById(orderId)->status, common::OrderStatus::Reserved);

    // 2단계: 승인 처리 - 재고(2) < 주문 수량(10) 이므로 재고 부족 분기로 처리되어야 한다.
    const auto approvalResult = approvalController.approve(orderId);
    ASSERT_TRUE(approvalResult.success);
    EXPECT_EQ(approvalResult.resultingStatus, common::OrderStatus::Producing);

    {
        const auto order = orderModel->findById(orderId);
        ASSERT_TRUE(order.has_value());
        EXPECT_EQ(order->status, common::OrderStatus::Producing);
    }
    // 재고 부족 분기이므로 재고는 차감되지 않는다.
    EXPECT_EQ(sampleModel->findById("SMP-001")->stockQty, 2);

    // 생산 큐에 등록되었는지 확인: 부족분 = 10 - 2 = 8, 실생산량 = ceil(8/0.5) = 16.
    {
        const auto current = productionModel->getCurrentItem();
        ASSERT_TRUE(current.has_value());
        EXPECT_EQ(current->orderId, orderId);
        EXPECT_EQ(current->shortageQty, 8);
        EXPECT_EQ(current->actualProductionQty, 16);
    }

    // 아직 출고 대상이 아니어야 한다(CONFIRMED가 아니므로).
    EXPECT_TRUE(shipmentController.getShippableOrders().empty());

    // 3단계: 생산 완료 판정을 위해 완료 예정 시각을 지나도록 대기한 뒤 ProductionController::getStatus 호출.
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    const auto statusView = productionController.getStatus();

    EXPECT_FALSE(statusView.currentItem.has_value());
    EXPECT_TRUE(statusView.waitingQueue.empty());

    {
        const auto order = orderModel->findById(orderId);
        ASSERT_TRUE(order.has_value());
        EXPECT_EQ(order->status, common::OrderStatus::Confirmed);
    }
    // 실생산량(16) 전량이 재고에 반영되어야 한다(수율 재적용 없음): 2(기존) + 16 = 18.
    EXPECT_EQ(sampleModel->findById("SMP-001")->stockQty, 18);

    // 4단계: 이제 CONFIRMED 상태이므로 출고 대상 목록에 포함되어야 한다.
    {
        const auto shippable = shipmentController.getShippableOrders();
        ASSERT_EQ(shippable.size(), 1u);
        EXPECT_EQ(shippable.front().orderId, orderId);
    }

    // 5단계: 출고 처리 -> RELEASE 전환.
    EXPECT_TRUE(shipmentController.release(orderId));
    {
        const auto order = orderModel->findById(orderId);
        ASSERT_TRUE(order.has_value());
        EXPECT_EQ(order->status, common::OrderStatus::Release);
    }

    // 출고 완료 후에는 더 이상 출고 대상 목록에 포함되지 않아야 한다.
    EXPECT_TRUE(shipmentController.getShippableOrders().empty());
}

}  // namespace
}  // namespace controller

#endif  // _DEBUG
