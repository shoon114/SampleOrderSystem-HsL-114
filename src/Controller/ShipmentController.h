#pragma once

// ShipmentController module
// 근거: docs/design/modules/shipment_controller.md
//
// 출고 대기(CONFIRMED) 상태 주문 목록을 조회하고, 특정 주문에 대해 출고를 처리하는
// "출고 처리" 메뉴를 담당한다.

#include <memory>
#include <vector>

#include "Common/Common.h"
#include "Model/OrderModel.h"

namespace controller {

class ShipmentController {
public:
    explicit ShipmentController(std::shared_ptr<model::OrderModel> orderModel);

    // CONFIRMED 상태 주문 목록 조회.
    std::vector<model::Order> getShippableOrders() const;

    // OrderModel CONFIRMED -> RELEASE 전환. 대상이 CONFIRMED가 아니면 false 반환.
    bool release(const common::OrderId& orderId);

private:
    std::shared_ptr<model::OrderModel> orderModel_;
};

} // namespace controller
