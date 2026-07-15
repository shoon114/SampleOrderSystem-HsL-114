# Common (추가 module)

page.7~22 명세 전반에서 공통으로 사용되는 개념을 근거로 도출한 요구사항이다.

## 역할

여러 module에서 공유하는 타입, enum, 계산 유틸리티를 제공한다. 특정 Model/Controller에 종속되지 않는 순수 공용 요소만 포함한다.

## 요구사항

1. **주문 상태 enum**: `RESERVED`, `REJECTED`, `PRODUCING`, `CONFIRMED`, `RELEASE` 5가지 값을 정의한다. (`constraints.md` 참고)
2. **채번 유틸**: 주문번호(예: `ORD-YYYYMMDD-XXXX`) 등 식별자 생성 규칙을 제공한다. 시료 ID는 시료 등록 시 사용자가 직접 입력하는 값이므로 채번 대상이 아니다. 주문번호는 프로그램 재실행 시에도 중복되지 않도록, 영속화된 기존 주문 데이터를 조회하여 그 다음 순번으로 이어서 채번한다.
3. **생산량/생산시간 계산 유틸**
   - 실 생산량 = ceil(부족분 / 수율)
   - 총 생산 시간 = 평균 생산시간 × 실 생산량
4. **시간 유틸**: 현재 시각(현실 시간) 조회, 완료 예정 시각 계산(시작 시각 + 총 생산 시간) 기능을 제공한다.
5. Common은 다른 module(View/Controller/Model/PersistenceInterface)에 의존하지 않는다. 다른 module이 Common에 의존하는 단방향 구조를 가진다.
