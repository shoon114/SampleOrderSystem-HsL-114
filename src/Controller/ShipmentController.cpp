#include "Controller/ShipmentController.h"

namespace controller {

ShipmentController::ShipmentController(std::shared_ptr<model::OrderModel> orderModel)
    : orderModel_(std::move(orderModel)) {
}

std::vector<model::Order> ShipmentController::getShippableOrders() const {
    return orderModel_->findByStatus(common::OrderStatus::Confirmed);
}

bool ShipmentController::release(const common::OrderId& orderId) {
    return orderModel_->release(orderId);
}

} // namespace controller
