// OrderController module Unit Test
// 근거: docs/design/modules/order_controller.md, docs/requirement/modules/order_controller.md
//
// docs/rule/test.md 규칙에 따라 GTest 기반 TC를 작성하고, _DEBUG(DEBUG build)에서만
// 빌드되도록 조건 처리한다. 구현 파일(OrderController.cpp)과는 별도 파일로 관리한다.

#ifdef _DEBUG

#include "Controller/OrderController.h"

#include <filesystem>
#include <memory>

#include <gtest/gtest.h>

#include "Model/OrderModel.h"
#include "Model/SampleModel.h"
#include "Persistence/JsonFileRepository.h"

namespace controller {
namespace {

using persistence::JsonFileRepository;

class OrderControllerTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto testName =
            ::testing::UnitTest::GetInstance()->current_test_info()->name();
        const auto dir = std::filesystem::temp_directory_path() /
                          "SampleOrderSystem_OrderControllerTest";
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

// 요구사항 #2: 등록되지 않은 시료 ID로 주문 시 실패해야 한다.
TEST_F(OrderControllerTest, CreateOrder_UnregisteredSampleId_Fails) {
    auto sampleModel = makeSampleModel();
    auto orderModel = makeOrderModel();
    OrderController controller(sampleModel, orderModel);

    CreateOrderRequest req{"NO-SUCH-ID", "Customer-A", 5};
    const auto result = controller.createOrder(req);

    EXPECT_FALSE(result.success);
    EXPECT_FALSE(result.errorMessage.empty());
    EXPECT_TRUE(orderModel->getAllOrders().empty());
}

// 요구사항 #2: 주문 수량이 0이면 실패해야 한다.
TEST_F(OrderControllerTest, CreateOrder_ZeroQuantity_Fails) {
    auto sampleModel = makeSampleModel();
    sampleModel->registerSample(makeSample("SMP-001", 10));
    auto orderModel = makeOrderModel();
    OrderController controller(sampleModel, orderModel);

    CreateOrderRequest req{"SMP-001", "Customer-A", 0};
    const auto result = controller.createOrder(req);

    EXPECT_FALSE(result.success);
    EXPECT_TRUE(orderModel->getAllOrders().empty());
}

// 요구사항 #2: 주문 수량이 음수이면 실패해야 한다.
TEST_F(OrderControllerTest, CreateOrder_NegativeQuantity_Fails) {
    auto sampleModel = makeSampleModel();
    sampleModel->registerSample(makeSample("SMP-001", 10));
    auto orderModel = makeOrderModel();
    OrderController controller(sampleModel, orderModel);

    CreateOrderRequest req{"SMP-001", "Customer-A", -3};
    const auto result = controller.createOrder(req);

    EXPECT_FALSE(result.success);
}

// 요구사항 #3, #4: 검증 통과 시 RESERVED 상태 주문이 생성되고 orderId가 반환되어야 한다.
TEST_F(OrderControllerTest, CreateOrder_ValidInput_CreatesReservedOrderAndReturnsOrderId) {
    auto sampleModel = makeSampleModel();
    sampleModel->registerSample(makeSample("SMP-001", 10));
    auto orderModel = makeOrderModel();
    OrderController controller(sampleModel, orderModel);

    CreateOrderRequest req{"SMP-001", "Customer-A", 5};
    const auto result = controller.createOrder(req);

    ASSERT_TRUE(result.success);
    EXPECT_FALSE(result.orderId.empty());
    EXPECT_TRUE(result.errorMessage.empty());

    const auto found = orderModel->findById(result.orderId);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->status, common::OrderStatus::Reserved);
    EXPECT_EQ(found->sampleId, "SMP-001");
    EXPECT_EQ(found->customerName, "Customer-A");
    EXPECT_EQ(found->quantity, 5);
}

// 요구사항 #5: 주문 생성 시점에는 재고가 차감되지 않아야 한다.
TEST_F(OrderControllerTest, CreateOrder_DoesNotDecreaseStock) {
    auto sampleModel = makeSampleModel();
    sampleModel->registerSample(makeSample("SMP-001", 10));
    auto orderModel = makeOrderModel();
    OrderController controller(sampleModel, orderModel);

    CreateOrderRequest req{"SMP-001", "Customer-A", 5};
    controller.createOrder(req);

    const auto sample = sampleModel->findById("SMP-001");
    ASSERT_TRUE(sample.has_value());
    EXPECT_EQ(sample->stockQty, 10);
}

}  // namespace
}  // namespace controller

#endif  // _DEBUG
