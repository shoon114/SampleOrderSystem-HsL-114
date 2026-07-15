#pragma once

// OrderModel module
// 근거: docs/design/modules/order_model.md
//
// 주문(Order)의 속성 정보와 상태 전이(RESERVED/REJECTED/PRODUCING/CONFIRMED/RELEASE)를 관리한다.

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Common/Common.h"
#include "Persistence/IRecordRepository.h"

namespace model {

struct Order {
    common::OrderId orderId;
    common::SampleId sampleId;
    std::string customerName;
    int quantity;
    common::OrderStatus status;
    common::TimePoint createdAt;
};

class OrderModel {
public:
    explicit OrderModel(std::shared_ptr<persistence::IRecordRepository> repository);

    // RESERVED 상태로 신규 주문 생성. 저장소에 영속화된 기존 주문번호 목록을 조회한 뒤
    // common::IdGenerator::nextOrderId(now, existingOrderIds)로 채번하여, 재실행 후에도 중복되지 않도록 한다.
    common::OrderId createOrder(const common::SampleId& sampleId,
                                 const std::string& customerName,
                                 int quantity);

    // 아래 5개 함수는 명세된 상태 전이만 허용하며, 그 외 상태에서 호출 시 false 반환.
    bool approveConfirmed(const common::OrderId& orderId);   // RESERVED -> CONFIRMED
    bool approveProducing(const common::OrderId& orderId);   // RESERVED -> PRODUCING
    bool reject(const common::OrderId& orderId);             // RESERVED -> REJECTED
    bool completeProduction(const common::OrderId& orderId); // PRODUCING -> CONFIRMED
    bool release(const common::OrderId& orderId);             // CONFIRMED -> RELEASE

    std::optional<Order> findById(const common::OrderId& orderId) const;
    std::vector<Order> findByStatus(common::OrderStatus status) const;
    std::vector<Order> getAllOrders() const;

private:
    static persistence::Record toRecord(const Order& order);
    static Order fromRecord(const persistence::Record& record);

    // from 상태의 주문에 대해 to 상태로 전이한다. 주문이 없거나 현재 상태가 from이 아니면 false 반환.
    bool transition(const common::OrderId& orderId, common::OrderStatus from, common::OrderStatus to);

    std::shared_ptr<persistence::IRecordRepository> repository_;
};

} // namespace model
