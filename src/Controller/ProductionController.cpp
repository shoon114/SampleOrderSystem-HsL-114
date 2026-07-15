#include "Controller/ProductionController.h"

namespace controller {

ProductionController::ProductionController(std::shared_ptr<model::ProductionModel> productionModel,
                                             std::shared_ptr<model::OrderModel> orderModel,
                                             std::shared_ptr<model::SampleModel> sampleModel)
    : productionModel_(std::move(productionModel)),
      orderModel_(std::move(orderModel)),
      sampleModel_(std::move(sampleModel)) {
}

ProductionStatusView ProductionController::getStatus() {
    const common::TimePoint now = common::TimeUtil::now();
    const std::vector<model::ProductionItem> completedItems =
        productionModel_->checkAndCompleteProduction(now);

    for (const auto& completed : completedItems) {
        orderModel_->completeProduction(completed.orderId);
        // 수율 재적용 없음: 실 생산량(actualProductionQty) 전량을 재고에 그대로 반영한다.
        sampleModel_->increaseStock(completed.sampleId, completed.actualProductionQty);
    }

    ProductionStatusView view;
    view.currentItem = productionModel_->getCurrentItem();
    view.waitingQueue = productionModel_->getWaitingQueue();
    return view;
}

} // namespace controller
