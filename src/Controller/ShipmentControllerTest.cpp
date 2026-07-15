// ShipmentController module Unit Test
// 근거: docs/design/modules/shipment_controller.md, docs/requirement/modules/shipment_controller.md
//
// docs/rule/test.md 규칙에 따라 GTest 기반 TC를 작성하고, _DEBUG(DEBUG build)에서만
// 빌드되도록 조건 처리한다. 구현 파일(ShipmentController.cpp)과는 별도 파일로 관리한다.

#ifdef _DEBUG

#include "Controller/ShipmentController.h"

#include <filesystem>
#include <memory>

#include <gtest/gtest.h>

#include "Model/OrderModel.h"
#include "Persistence/JsonFileRepository.h"

namespace controller {
namespace {

using persistence::JsonFileRepository;

class ShipmentControllerTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto testName =
            ::testing::UnitTest::GetInstance()->current_test_info()->name();
        filePath_ = std::filesystem::temp_directory_path() /
                    "SampleOrderSystem_ShipmentControllerTest" /
                    (std::string("order_") + testName + ".json");

        std::error_code ec;
        std::filesystem::remove(filePath_, ec);
    }

    void TearDown() override {
        std::error_code ec;
        std::filesystem::remove(filePath_, ec);
        std::filesystem::remove(filePath_.parent_path(), ec);
    }

    std::shared_ptr<model::OrderModel> makeOrderModel() {
        return std::make_shared<model::OrderModel>(
            std::make_shared<JsonFileRepository>(filePath_));
    }

    std::filesystem::path filePath_;
};

// 요구사항 #1: CONFIRMED 상태의 주문만 출고 가능 목록에 포함되어야 한다.
TEST_F(ShipmentControllerTest, GetShippableOrders_ReturnsOnlyConfirmedOrders) {
    auto orderModel = makeOrderModel();
    ShipmentController controller(orderModel);

    const auto reservedId = orderModel->createOrder("SMP-001", "Customer-A", 5);
    const auto toConfirmId = orderModel->createOrder("SMP-002", "Customer-B", 3);
    const auto toReleaseId = orderModel->createOrder("SMP-003", "Customer-C", 2);

    orderModel->approveConfirmed(toConfirmId);
    orderModel->approveConfirmed(toReleaseId);
    orderModel->release(toReleaseId);
    // reservedId는 RESERVED 상태로 남겨둠.

    const auto shippable = controller.getShippableOrders();
    ASSERT_EQ(shippable.size(), 1u);
    EXPECT_EQ(shippable.front().orderId, toConfirmId);
    (void)reservedId;
}

// 요구사항 #1: CONFIRMED 주문이 없으면 빈 목록을 반환해야 한다.
TEST_F(ShipmentControllerTest, GetShippableOrders_NoConfirmedOrders_ReturnsEmpty) {
    auto orderModel = makeOrderModel();
    ShipmentController controller(orderModel);

    orderModel->createOrder("SMP-001", "Customer-A", 5);  // RESERVED

    EXPECT_TRUE(controller.getShippableOrders().empty());
}

// 요구사항 #2, #3: CONFIRMED 상태의 주문은 출고 처리(RELEASE 전환)에 성공해야 한다.
TEST_F(ShipmentControllerTest, Release_ConfirmedOrder_Succeeds) {
    auto orderModel = makeOrderModel();
    ShipmentController controller(orderModel);

    const auto orderId = orderModel->createOrder("SMP-001", "Customer-A", 5);
    orderModel->approveConfirmed(orderId);

    EXPECT_TRUE(controller.release(orderId));

    const auto found = orderModel->findById(orderId);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->status, common::OrderStatus::Release);
}

// 요구사항 #3: CONFIRMED가 아닌 주문(RESERVED)에 대한 출고 처리는 실패해야 한다.
TEST_F(ShipmentControllerTest, Release_ReservedOrder_Fails) {
    auto orderModel = makeOrderModel();
    ShipmentController controller(orderModel);

    const auto orderId = orderModel->createOrder("SMP-001", "Customer-A", 5);

    EXPECT_FALSE(controller.release(orderId));

    const auto found = orderModel->findById(orderId);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->status, common::OrderStatus::Reserved);
}

// 요구사항 #3: 이미 RELEASE된 주문을 다시 출고 처리하면 실패해야 한다.
TEST_F(ShipmentControllerTest, Release_AlreadyReleasedOrder_Fails) {
    auto orderModel = makeOrderModel();
    ShipmentController controller(orderModel);

    const auto orderId = orderModel->createOrder("SMP-001", "Customer-A", 5);
    orderModel->approveConfirmed(orderId);
    ASSERT_TRUE(controller.release(orderId));

    EXPECT_FALSE(controller.release(orderId));
}

// 존재하지 않는 주문 ID에 대한 출고 처리는 실패해야 한다.
TEST_F(ShipmentControllerTest, Release_NonExistentOrderId_Fails) {
    auto orderModel = makeOrderModel();
    ShipmentController controller(orderModel);

    EXPECT_FALSE(controller.release("NO-SUCH-ORDER"));
}

}  // namespace
}  // namespace controller

#endif  // _DEBUG
