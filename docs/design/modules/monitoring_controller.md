# MonitoringController Design

근거: `docs/requirement/modules/monitoring_controller.md`

## Module의 역할

상태별 주문 건수(REJECTED 제외)와 시료별 재고 현황(여유/부족/고갈)을 조회하는 "모니터링" 메뉴를 담당한다.

## Module Public API

```cpp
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
};

} // namespace controller
```

## Module Dependency

- `model` — `OrderModel`, `SampleModel`
- `common` — `SampleId`
