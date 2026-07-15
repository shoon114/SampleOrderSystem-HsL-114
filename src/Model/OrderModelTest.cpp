// OrderModel module Unit Test
// 근거: docs/design/modules/order_model.md, docs/requirement/modules/order_model.md
//
// docs/rule/test.md 규칙에 따라 GTest 기반 TC를 작성하고, _DEBUG(DEBUG build)에서만
// 빌드되도록 조건 처리한다. 구현 파일(OrderModel.cpp)과는 별도 파일로 관리한다.

#ifdef _DEBUG

#include "Model/OrderModel.h"

#include <filesystem>
#include <memory>

#include <gtest/gtest.h>

#include "Persistence/JsonFileRepository.h"

namespace model {
namespace {

using common::OrderStatus;
using persistence::JsonFileRepository;

// 각 테스트마다 독립된 임시 파일 경로를 사용하고, 테스트 종료 후 정리(cleanup)한다.
class OrderModelTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto testName =
            ::testing::UnitTest::GetInstance()->current_test_info()->name();
        filePath_ = std::filesystem::temp_directory_path() /
                    "SampleOrderSystem_OrderModelTest" /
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

    std::filesystem::path filePath_;
};

// 요구사항 #1,#2: createOrder는 RESERVED 상태로 신규 주문을 생성해야 한다.
TEST_F(OrderModelTest, CreateOrder_CreatesReservedOrderWithGivenAttributes) {
    OrderModel model(makeRepository());

    const auto orderId = model.createOrder("SMP-001", "Customer-A", 10);

    const auto found = model.findById(orderId);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->sampleId, "SMP-001");
    EXPECT_EQ(found->customerName, "Customer-A");
    EXPECT_EQ(found->quantity, 10);
    EXPECT_EQ(found->status, OrderStatus::Reserved);
}

// 요구사항 #2: 여러 건 생성 시 서로 다른(중복되지 않는) 주문번호가 채번되어야 한다.
TEST_F(OrderModelTest, CreateOrder_MultipleOrders_GeneratesUniqueOrderIds) {
    OrderModel model(makeRepository());

    const auto id1 = model.createOrder("SMP-001", "Customer-A", 10);
    const auto id2 = model.createOrder("SMP-001", "Customer-B", 5);
    const auto id3 = model.createOrder("SMP-002", "Customer-C", 3);

    EXPECT_NE(id1, id2);
    EXPECT_NE(id2, id3);
    EXPECT_NE(id1, id3);
    EXPECT_EQ(model.getAllOrders().size(), 3u);
}

// 요구사항(plan.md): 재실행 시나리오 - 기존 데이터가 있는 상태에서 새 OrderModel
// 인스턴스로 채번해도 중복 없이 이어져야 한다.
TEST_F(OrderModelTest, CreateOrder_AfterRestart_ContinuesSequenceWithoutDuplication) {
    common::OrderId firstId;
    common::OrderId secondId;
    {
        OrderModel model(makeRepository());
        firstId = model.createOrder("SMP-001", "Customer-A", 10);
    }
    common::OrderId thirdId;
    {
        OrderModel reopened(makeRepository());
        secondId = reopened.createOrder("SMP-001", "Customer-B", 5);
        thirdId = reopened.createOrder("SMP-001", "Customer-C", 7);
    }

    EXPECT_NE(firstId, secondId);
    EXPECT_NE(secondId, thirdId);
    EXPECT_NE(firstId, thirdId);

    OrderModel verify(makeRepository());
    EXPECT_EQ(verify.getAllOrders().size(), 3u);
}

// ---------------------------------------------------------------------------
// 5개 정상 상태 전이
// ---------------------------------------------------------------------------

// RESERVED -> CONFIRMED (승인, 재고 충분)
TEST_F(OrderModelTest, ApproveConfirmed_FromReserved_TransitionsToConfirmed) {
    OrderModel model(makeRepository());
    const auto orderId = model.createOrder("SMP-001", "Customer-A", 10);

    EXPECT_TRUE(model.approveConfirmed(orderId));

    const auto found = model.findById(orderId);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->status, OrderStatus::Confirmed);
}

// RESERVED -> PRODUCING (승인, 재고 부족)
TEST_F(OrderModelTest, ApproveProducing_FromReserved_TransitionsToProducing) {
    OrderModel model(makeRepository());
    const auto orderId = model.createOrder("SMP-001", "Customer-A", 10);

    EXPECT_TRUE(model.approveProducing(orderId));

    const auto found = model.findById(orderId);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->status, OrderStatus::Producing);
}

// RESERVED -> REJECTED (주문 거절)
TEST_F(OrderModelTest, Reject_FromReserved_TransitionsToRejected) {
    OrderModel model(makeRepository());
    const auto orderId = model.createOrder("SMP-001", "Customer-A", 10);

    EXPECT_TRUE(model.reject(orderId));

    const auto found = model.findById(orderId);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->status, OrderStatus::Rejected);
}

// PRODUCING -> CONFIRMED (생산 완료)
TEST_F(OrderModelTest, CompleteProduction_FromProducing_TransitionsToConfirmed) {
    OrderModel model(makeRepository());
    const auto orderId = model.createOrder("SMP-001", "Customer-A", 10);
    ASSERT_TRUE(model.approveProducing(orderId));

    EXPECT_TRUE(model.completeProduction(orderId));

    const auto found = model.findById(orderId);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->status, OrderStatus::Confirmed);
}

// CONFIRMED -> RELEASE (출고 처리)
TEST_F(OrderModelTest, Release_FromConfirmed_TransitionsToRelease) {
    OrderModel model(makeRepository());
    const auto orderId = model.createOrder("SMP-001", "Customer-A", 10);
    ASSERT_TRUE(model.approveConfirmed(orderId));

    EXPECT_TRUE(model.release(orderId));

    const auto found = model.findById(orderId);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->status, OrderStatus::Release);
}

// ---------------------------------------------------------------------------
// 허용되지 않은 상태 전이는 모두 거부(false)되어야 하며 상태가 변경되지 않아야 한다.
// ---------------------------------------------------------------------------

TEST_F(OrderModelTest, ApproveConfirmed_FromRejected_ReturnsFalseAndStateUnchanged) {
    OrderModel model(makeRepository());
    const auto orderId = model.createOrder("SMP-001", "Customer-A", 10);
    ASSERT_TRUE(model.reject(orderId));

    EXPECT_FALSE(model.approveConfirmed(orderId));
    EXPECT_EQ(model.findById(orderId)->status, OrderStatus::Rejected);
}

TEST_F(OrderModelTest, ApproveProducing_FromConfirmed_ReturnsFalseAndStateUnchanged) {
    OrderModel model(makeRepository());
    const auto orderId = model.createOrder("SMP-001", "Customer-A", 10);
    ASSERT_TRUE(model.approveConfirmed(orderId));

    EXPECT_FALSE(model.approveProducing(orderId));
    EXPECT_EQ(model.findById(orderId)->status, OrderStatus::Confirmed);
}

TEST_F(OrderModelTest, Reject_FromProducing_ReturnsFalseAndStateUnchanged) {
    OrderModel model(makeRepository());
    const auto orderId = model.createOrder("SMP-001", "Customer-A", 10);
    ASSERT_TRUE(model.approveProducing(orderId));

    EXPECT_FALSE(model.reject(orderId));
    EXPECT_EQ(model.findById(orderId)->status, OrderStatus::Producing);
}

TEST_F(OrderModelTest, CompleteProduction_FromReserved_ReturnsFalseAndStateUnchanged) {
    OrderModel model(makeRepository());
    const auto orderId = model.createOrder("SMP-001", "Customer-A", 10);

    EXPECT_FALSE(model.completeProduction(orderId));
    EXPECT_EQ(model.findById(orderId)->status, OrderStatus::Reserved);
}

TEST_F(OrderModelTest, CompleteProduction_FromConfirmed_ReturnsFalseAndStateUnchanged) {
    OrderModel model(makeRepository());
    const auto orderId = model.createOrder("SMP-001", "Customer-A", 10);
    ASSERT_TRUE(model.approveConfirmed(orderId));

    EXPECT_FALSE(model.completeProduction(orderId));
    EXPECT_EQ(model.findById(orderId)->status, OrderStatus::Confirmed);
}

TEST_F(OrderModelTest, Release_FromReserved_ReturnsFalseAndStateUnchanged) {
    OrderModel model(makeRepository());
    const auto orderId = model.createOrder("SMP-001", "Customer-A", 10);

    EXPECT_FALSE(model.release(orderId));
    EXPECT_EQ(model.findById(orderId)->status, OrderStatus::Reserved);
}

TEST_F(OrderModelTest, Release_FromProducing_ReturnsFalseAndStateUnchanged) {
    OrderModel model(makeRepository());
    const auto orderId = model.createOrder("SMP-001", "Customer-A", 10);
    ASSERT_TRUE(model.approveProducing(orderId));

    EXPECT_FALSE(model.release(orderId));
    EXPECT_EQ(model.findById(orderId)->status, OrderStatus::Producing);
}

TEST_F(OrderModelTest, Release_FromRelease_ReturnsFalseAndStateUnchanged) {
    OrderModel model(makeRepository());
    const auto orderId = model.createOrder("SMP-001", "Customer-A", 10);
    ASSERT_TRUE(model.approveConfirmed(orderId));
    ASSERT_TRUE(model.release(orderId));

    EXPECT_FALSE(model.release(orderId));
    EXPECT_EQ(model.findById(orderId)->status, OrderStatus::Release);
}

TEST_F(OrderModelTest, AnyTransition_OnNonExistentOrderId_ReturnsFalse) {
    OrderModel model(makeRepository());

    EXPECT_FALSE(model.approveConfirmed("NO-SUCH-ID"));
    EXPECT_FALSE(model.approveProducing("NO-SUCH-ID"));
    EXPECT_FALSE(model.reject("NO-SUCH-ID"));
    EXPECT_FALSE(model.completeProduction("NO-SUCH-ID"));
    EXPECT_FALSE(model.release("NO-SUCH-ID"));
}

// ---------------------------------------------------------------------------
// 조회
// ---------------------------------------------------------------------------

// 요구사항 #4: findByStatus는 해당 상태의 주문만 반환해야 한다.
TEST_F(OrderModelTest, FindByStatus_ReturnsOnlyMatchingStatusOrders) {
    OrderModel model(makeRepository());

    const auto reservedId = model.createOrder("SMP-001", "Customer-A", 10);
    const auto confirmedId = model.createOrder("SMP-001", "Customer-B", 5);
    const auto rejectedId = model.createOrder("SMP-001", "Customer-C", 3);
    ASSERT_TRUE(model.approveConfirmed(confirmedId));
    ASSERT_TRUE(model.reject(rejectedId));

    const auto reservedOrders = model.findByStatus(OrderStatus::Reserved);
    ASSERT_EQ(reservedOrders.size(), 1u);
    EXPECT_EQ(reservedOrders.front().orderId, reservedId);

    const auto confirmedOrders = model.findByStatus(OrderStatus::Confirmed);
    ASSERT_EQ(confirmedOrders.size(), 1u);
    EXPECT_EQ(confirmedOrders.front().orderId, confirmedId);

    EXPECT_TRUE(model.findByStatus(OrderStatus::Release).empty());
}

// 요구사항 #4: getAllOrders는 상태와 무관하게 전체 주문을 반환해야 한다.
TEST_F(OrderModelTest, GetAllOrders_ReturnsAllOrdersRegardlessOfStatus) {
    OrderModel model(makeRepository());

    model.createOrder("SMP-001", "Customer-A", 10);
    const auto id2 = model.createOrder("SMP-001", "Customer-B", 5);
    model.reject(id2);

    EXPECT_EQ(model.getAllOrders().size(), 2u);
}

TEST_F(OrderModelTest, FindById_NonExistentId_ReturnsNullopt) {
    OrderModel model(makeRepository());

    EXPECT_FALSE(model.findById("NO-SUCH-ID").has_value());
}

// 요구사항 #5: PersistenceInterface(JsonFileRepository)를 통해 저장된 주문/상태가
// 재실행(다른 OrderModel 인스턴스, 동일 파일) 후에도 유지되어야 한다.
TEST_F(OrderModelTest, DataPersistsAcrossModelInstances) {
    common::OrderId orderId;
    {
        OrderModel model(makeRepository());
        orderId = model.createOrder("SMP-001", "Customer-A", 10);
        model.approveProducing(orderId);
    }
    {
        OrderModel reopened(makeRepository());
        const auto found = reopened.findById(orderId);
        ASSERT_TRUE(found.has_value());
        EXPECT_EQ(found->status, OrderStatus::Producing);
        EXPECT_EQ(found->customerName, "Customer-A");
    }
}

}  // namespace
}  // namespace model

#endif  // _DEBUG
