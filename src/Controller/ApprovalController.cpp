#include "Controller/ApprovalController.h"

namespace controller {

ApprovalController::ApprovalController(std::shared_ptr<model::OrderModel> orderModel,
                                         std::shared_ptr<model::SampleModel> sampleModel,
                                         std::shared_ptr<model::ProductionModel> productionModel)
    : orderModel_(std::move(orderModel)),
      sampleModel_(std::move(sampleModel)),
      productionModel_(std::move(productionModel)) {}

std::vector<model::Order> ApprovalController::getPendingOrders() const {
    return orderModel_->findByStatus(common::OrderStatus::Reserved);
}

ApprovalResult ApprovalController::approve(const common::OrderId& orderId) {
    ApprovalResult result{};
    result.success = false;

    std::optional<model::Order> orderOpt = orderModel_->findById(orderId);
    if (!orderOpt.has_value()) {
        result.errorMessage = "주문을 찾을 수 없습니다: " + orderId;
        return result;
    }

    const model::Order& order = orderOpt.value();
    if (order.status != common::OrderStatus::Reserved) {
        result.errorMessage = "RESERVED 상태의 주문만 승인할 수 있습니다: " + orderId;
        return result;
    }

    std::optional<model::Sample> sampleOpt = sampleModel_->findById(order.sampleId);
    if (!sampleOpt.has_value()) {
        result.errorMessage = "시료를 찾을 수 없습니다: " + order.sampleId;
        return result;
    }

    const model::Sample& sample = sampleOpt.value();

    if (sample.stockQty >= order.quantity) {
        // 재고 충분: 재고 차감 + CONFIRMED 전환.
        if (!sampleModel_->decreaseStock(sample.id, order.quantity)) {
            result.errorMessage = "재고 차감에 실패했습니다: " + order.sampleId;
            return result;
        }
        if (!orderModel_->approveConfirmed(orderId)) {
            result.errorMessage = "주문 상태 전환에 실패했습니다: " + orderId;
            return result;
        }
        result.success = true;
        result.resultingStatus = common::OrderStatus::Confirmed;
        return result;
    }

    // 재고 부족: 생산 큐 등록 + PRODUCING 전환.
    productionModel_->enqueue(orderId,
                               order.sampleId,
                               order.quantity,
                               sample.stockQty,
                               sample.yieldRate,
                               sample.avgProductionMinutes,
                               common::TimeUtil::now());

    if (!orderModel_->approveProducing(orderId)) {
        result.errorMessage = "주문 상태 전환에 실패했습니다: " + orderId;
        return result;
    }

    result.success = true;
    result.resultingStatus = common::OrderStatus::Producing;
    return result;
}

bool ApprovalController::reject(const common::OrderId& orderId) {
    return orderModel_->reject(orderId);
}

} // namespace controller
