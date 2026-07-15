#pragma once

// OrderController module
// 근거: docs/design/modules/order_controller.md
//
// 고객의 시료 요청을 입력받아 검증한 뒤, OrderModel에 주문(예약) 생성을 요청하는
// "시료 주문" 메뉴를 담당한다. 재고 확인/차감은 수행하지 않는다.

#include <memory>
#include <string>

#include "Common/Common.h"
#include "Model/OrderModel.h"
#include "Model/SampleModel.h"

namespace controller {

struct CreateOrderRequest {
    common::SampleId sampleId;
    std::string customerName;
    int quantity;
};

struct CreateOrderResult {
    bool success;
    common::OrderId orderId;   // success == true 일 때만 유효
    std::string errorMessage;  // success == false 일 때만 유효
};

class OrderController {
public:
    OrderController(std::shared_ptr<model::SampleModel> sampleModel,
                     std::shared_ptr<model::OrderModel> orderModel);

    // 검증 항목: sampleId가 SampleModel에 등록되어 있는지, quantity가 0보다 큰지.
    // 검증 통과 시 OrderModel에 RESERVED 상태 주문 생성을 요청한다.
    CreateOrderResult createOrder(const CreateOrderRequest& request);

private:
    std::shared_ptr<model::SampleModel> sampleModel_;
    std::shared_ptr<model::OrderModel> orderModel_;
};

} // namespace controller
