# OrderModel (Model)

`docs/requirement/requirements.pdf` p.7~8, p.14~23 을 근거로 도출한 요구사항이다.

## 역할

주문(Order)의 정보와 상태 전이를 관리한다.

## 요구사항

1. **속성 관리**: 주문번호(고유, 자동 채번), 시료 ID, 고객명, 주문 수량, 현재 상태, 생성 일시를 보유한다.
2. **생성**: 새로운 주문을 `RESERVED` 상태로 생성하고 고유 주문번호를 채번한다.
3. **상태 전이 관리**: 아래 전이만 허용하며, 그 외의 상태 변경은 거부한다.
   - `RESERVED → REJECTED` (주문 거절)
   - `RESERVED → CONFIRMED` (승인, 재고 충분)
   - `RESERVED → PRODUCING` (승인, 재고 부족)
   - `PRODUCING → CONFIRMED` (생산 완료)
   - `CONFIRMED → RELEASE` (출고 처리)
4. **조회**
   - 전체 주문 목록 조회.
   - 특정 상태(`RESERVED`/`CONFIRMED`/`PRODUCING`/`RELEASE`/`REJECTED`)의 주문 목록 조회.
   - 주문번호로 단건 조회.
5. `PersistenceInterface`를 통해 주문 데이터를 저장·조회한다.
