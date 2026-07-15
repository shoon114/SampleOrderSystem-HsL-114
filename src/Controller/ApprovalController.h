#pragma once

// ApprovalController module
// 근거: docs/design/modules/approval_controller.md
//
// 접수된(RESERVED) 주문 목록을 조회하고, 특정 주문에 대해 재고 충분/부족 여부만
// 판단하여 승인 또는 거절을 처리하는 "주문 승인/거절" 메뉴를 담당한다.
// 부족분/실 생산량/총 생산시간 계산은 ProductionModel에 위임하며 이 module은
// 수행하지 않는다.

#include <memory>
#include <string>
#include <vector>

#include "Common/Common.h"
#include "Model/OrderModel.h"
#include "Model/ProductionModel.h"
#include "Model/SampleModel.h"

namespace controller {

struct ApprovalResult {
    bool success;
    common::OrderStatus resultingStatus; // CONFIRMED 또는 PRODUCING (success == true 일 때만 유효)
    std::string errorMessage;            // success == false 일 때만 유효
};

class ApprovalController {
public:
    ApprovalController(std::shared_ptr<model::OrderModel> orderModel,
                        std::shared_ptr<model::SampleModel> sampleModel,
                        std::shared_ptr<model::ProductionModel> productionModel);

    // RESERVED 상태 주문 목록 조회.
    std::vector<model::Order> getPendingOrders() const;

    // 재고 충분: SampleModel 재고 차감 + OrderModel CONFIRMED 전환.
    // 재고 부족: ProductionModel에 생산 항목 등록 요청(시료 ID/주문 수량/현재 재고 전달) + OrderModel PRODUCING 전환.
    ApprovalResult approve(const common::OrderId& orderId);

    // OrderModel REJECTED 전환.
    bool reject(const common::OrderId& orderId);

private:
    std::shared_ptr<model::OrderModel> orderModel_;
    std::shared_ptr<model::SampleModel> sampleModel_;
    std::shared_ptr<model::ProductionModel> productionModel_;
};

} // namespace controller
