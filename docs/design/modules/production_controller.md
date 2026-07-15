# ProductionController Design

근거: `docs/requirement/modules/production_controller.md`

## Module의 역할

생산 라인 현황 및 생산 대기열을 조회하고, 명령 입력 시점(현실 시간)을 기준으로 생산 완료 여부를 판정하여 `OrderModel`/`SampleModel`에 반영하는 "생산 라인" 메뉴를 담당한다. 실시간 타이머는 사용하지 않는다.

## Module Public API

```cpp
namespace controller {

struct ProductionStatusView {
    std::optional<model::ProductionItem> currentItem; // 진행 중 항목
    std::vector<model::ProductionItem> waitingQueue;   // 대기 큐, FIFO 순서
};

class ProductionController {
public:
    ProductionController(std::shared_ptr<model::ProductionModel> productionModel,
                          std::shared_ptr<model::OrderModel> orderModel,
                          std::shared_ptr<model::SampleModel> sampleModel);

    // 호출 시점(common::TimeUtil::now())을 ProductionModel에 전달해 완료 판정을 수행한 뒤,
    // 완료된 항목이 있으면 OrderModel(PRODUCING -> CONFIRMED)과 SampleModel(재고 증가, 수율 재적용 없음)에 반영하고,
    // 최신 진행 현황/대기 큐 스냅샷을 반환한다.
    ProductionStatusView getStatus();
};

} // namespace controller
```

## Module Dependency

- `model` — `ProductionModel`, `OrderModel`, `SampleModel`
- `common` — `TimeUtil`
