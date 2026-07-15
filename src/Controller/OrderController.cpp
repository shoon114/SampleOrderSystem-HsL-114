#include "Controller/OrderController.h"

namespace controller {

OrderController::OrderController(std::shared_ptr<model::SampleModel> sampleModel,
                                  std::shared_ptr<model::OrderModel> orderModel)
    : sampleModel_(std::move(sampleModel)), orderModel_(std::move(orderModel)) {}

CreateOrderResult OrderController::createOrder(const CreateOrderRequest& request) {
    if (!sampleModel_->findById(request.sampleId).has_value()) {
        return CreateOrderResult{false, common::OrderId{}, "등록되지 않은 시료 ID입니다."};
    }

    if (request.quantity <= 0) {
        return CreateOrderResult{false, common::OrderId{}, "주문 수량은 0보다 커야 합니다."};
    }

    common::OrderId orderId =
        orderModel_->createOrder(request.sampleId, request.customerName, request.quantity);

    return CreateOrderResult{true, orderId, std::string{}};
}

} // namespace controller
