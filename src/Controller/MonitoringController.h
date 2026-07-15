#pragma once

// MonitoringController module
// 근거: docs/design/modules/monitoring_controller.md
//
// 주문 현황(상태별 건수)과 재고 현황(시료별 재고 대비 주문 총 수량)을 조회하는
// "모니터링" 메뉴를 담당한다.

#include <memory>
#include <string>
#include <vector>

#include "Common/Common.h"
#include "Model/OrderModel.h"
#include "Model/SampleModel.h"

namespace controller {

struct OrderStatusCount {
    int reserved;
    int confirmed;
    int producing;
    int release;
};

// 여유: 재고 > 등록된 주문 총 요청 수량 / 부족: 재고 < 총 요청 수량 / 고갈: 재고 == 0
enum class StockLevel {
    Sufficient, // 여유
    Shortage,   // 부족
    Depleted    // 고갈
};

struct SampleStockView {
    common::SampleId sampleId;
    std::string name;
    int currentStock;
    int totalOrderedQty; // 해당 시료를 대상으로 한 전체 주문 수량의 합 (생산 중 여부 고려하지 않음)
    StockLevel level;
};

class MonitoringController {
public:
    MonitoringController(std::shared_ptr<model::OrderModel> orderModel,
                          std::shared_ptr<model::SampleModel> sampleModel);

    // RESERVED/CONFIRMED/PRODUCING/RELEASE 건수 집계. REJECTED는 집계에서 제외.
    OrderStatusCount getOrderStatusCount() const;

    // 시료별 재고 대비 상태 조회.
    std::vector<SampleStockView> getStockStatus() const;

private:
    std::shared_ptr<model::OrderModel> orderModel_;
    std::shared_ptr<model::SampleModel> sampleModel_;
};

} // namespace controller
