# ShipmentController (Controller)

`docs/requirement/requirements.pdf` p.22~23 을 근거로 도출한 요구사항이다.

## 역할

출고 대기(`CONFIRMED`) 상태 주문에 대해 출고를 실행하는 "출고 처리" 메뉴를 담당한다.

## 요구사항

1. **출고 가능 주문 목록 조회**
   - `OrderModel`로부터 `CONFIRMED` 상태의 주문 목록을 조회하여 반환한다.
2. **출고 처리**
   - 대상 주문을 선택받아 `OrderModel`의 주문 상태를 `RELEASE` 로 전환한다.
   - 출고 처리 일시를 기록한다.
3. 출고 대상은 `CONFIRMED` 상태의 주문으로 한정한다.
