#include "Controller/MonitoringController.h"

namespace controller {

MonitoringController::MonitoringController(std::shared_ptr<model::OrderModel> orderModel,
                                            std::shared_ptr<model::SampleModel> sampleModel)
    : orderModel_(std::move(orderModel)), sampleModel_(std::move(sampleModel)) {
}

OrderStatusCount MonitoringController::getOrderStatusCount() const {
    OrderStatusCount count{0, 0, 0, 0};

    const std::vector<model::Order> orders = orderModel_->getAllOrders();
    for (const auto& order : orders) {
        switch (order.status) {
            case common::OrderStatus::Reserved:
                ++count.reserved;
                break;
            case common::OrderStatus::Confirmed:
                ++count.confirmed;
                break;
            case common::OrderStatus::Producing:
                ++count.producing;
                break;
            case common::OrderStatus::Release:
                ++count.release;
                break;
            case common::OrderStatus::Rejected:
                // REJECTED는 집계에서 제외한다.
                break;
        }
    }

    return count;
}

std::vector<SampleStockView> MonitoringController::getStockStatus() const {
    std::vector<SampleStockView> result;

    const std::vector<model::Sample> samples = sampleModel_->getAllSamples();
    const std::vector<model::Order> orders = orderModel_->getAllOrders();

    result.reserve(samples.size());
    for (const auto& sample : samples) {
        int totalOrderedQty = 0;
        for (const auto& order : orders) {
            if (order.sampleId == sample.id) {
                totalOrderedQty += order.quantity;
            }
        }

        StockLevel level;
        if (sample.stockQty == 0) {
            level = StockLevel::Depleted;
        } else if (sample.stockQty < totalOrderedQty) {
            level = StockLevel::Shortage;
        } else {
            // sample.stockQty > totalOrderedQty 이거나
            // sample.stockQty == totalOrderedQty (재고가 0이 아니므로 고갈이 아니고,
            // 부족보다 적은 것은 아니므로 여유로 판단)
            level = StockLevel::Sufficient;
        }

        SampleStockView view;
        view.sampleId = sample.id;
        view.name = sample.name;
        view.currentStock = sample.stockQty;
        view.totalOrderedQty = totalOrderedQty;
        view.level = level;

        result.push_back(std::move(view));
    }

    return result;
}

} // namespace controller
