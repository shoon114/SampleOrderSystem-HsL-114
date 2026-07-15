# ApprovalController (Controller)

`docs/requirement/requirements.pdf` p.16~17 을 근거로 도출한 요구사항이다.

## 역할

접수된(`RESERVED`) 주문 목록을 확인하고, 특정 주문에 대해 승인 또는 거절을 처리하는 "주문 승인/거절" 메뉴를 담당한다.

## 요구사항

1. **접수된 주문 목록 조회**
   - `OrderModel`로부터 `RESERVED` 상태의 주문 목록을 조회하여 반환한다.
2. **주문 승인**
   - 대상 주문을 선택받아 `SampleModel`에서 해당 시료의 현재 재고와 주문 수량을 비교한다.
   - **재고 충분**: 재고를 주문 수량만큼 차감하고, `OrderModel`의 주문 상태를 즉시 `CONFIRMED` 로 전환한다.
   - **재고 부족**: 현재 확보된 재고만으로는 주문 수량을 채울 수 없다고 판단되면, `ProductionModel`에 해당 주문(시료 ID, 주문 수량, 현재 재고)을 생산 항목으로 등록(생산 큐에 추가) 요청하고, `OrderModel`의 주문 상태를 `PRODUCING` 으로 전환한다.
   - 이 module은 재고 충분/부족 여부만 판단하며, 부족분·실 생산량·총 생산시간 계산은 담당하지 않는다. 해당 계산(`constraints.md`의 ceil(부족분/수율), 평균생산시간×실생산량 규칙)은 `ProductionModel`이 수행한다.
3. **주문 거절**
   - 대상 주문을 선택받아 `OrderModel`의 주문 상태를 즉시 `REJECTED` 로 전환한다.
4. 승인/거절 대상은 `RESERVED` 상태의 주문으로 한정하며, 그 외 상태의 주문은 처리 대상에서 제외한다.
