# Module List

MVC 아키텍처를 기준으로 예상되는 module 목록이다. 각 module에 대한 상세 요구사항/제약사항은 이후 module level 요구공학 단계에서 정의한다.

## 1. View

콘솔 입출력을 담당하는 module.

| Module | 역할 |
| --- | --- |
| ConsoleView | 메뉴/결과/현황 등 화면 출력, 사용자 입력(메뉴 선택, 값 입력) 수신을 담당 |

## 2. Controller

핵심 요구사항의 6개 메뉴(시료 관리, 주문 접수, 주문 승인/거절, 생산 관리, 출고 처리, 모니터링)별로 독립적인 controller를 둔다.

| Module | 역할 |
| --- | --- |
| SampleController | 시료 등록/조회/검색 처리 |
| OrderController | 고객 주문 접수(예약) 처리 |
| ApprovalController | 접수된 주문에 대한 승인/거절 처리 |
| ProductionController | 생산 라인 현황, 생산 큐(대기 주문) 조회 처리 |
| ShipmentController | 출고 처리 |
| MonitoringController | 상태별 주문 수, 시료별 재고 현황 모니터링 처리 |

## 3. Model

| Module | 역할 |
| --- | --- |
| SampleModel | 시료(Sample) 정보(ID, 이름, 평균 생산시간, 수율) 및 재고 수량 관리 |
| OrderModel | 주문(Order) 정보(주문번호, 시료, 고객명, 수량, 상태) 및 상태 전이 관리 |
| ProductionModel | 생산 라인 상태, 생산 큐(FIFO), 생산량/생산시간 계산 및 생산 진행 관리 |

## 4. 추가 module

MVC 3요소 외에, project 구현에 필요하다고 판단되는 module이다.

| Module | 역할 |
| --- | --- |
| PersistenceInterface | 데이터 저장/조회를 위한 추상 인터페이스. 파일/JSON/DB 등 구체적인 저장 방식 변경 시 상위 module(Model)에 영향이 없도록 분리 |
| Common (Types/Enums/Utils) | 주문 상태(OrderStatus) 등 공통 enum·타입 정의, ID 채번, 시간 계산 등 공용 유틸리티 |
| Application (Composition Root) | 프로그램 진입점(main). Model/View/Controller 객체 생성 및 의존성 연결, 메인 메뉴 루프 실행 |

## 5. Module 구조도

```
Application (main)
  ├─ ConsoleView
  ├─ SampleController   ─┐
  ├─ OrderController     │
  ├─ ApprovalController  ├─ SampleModel / OrderModel / ProductionModel
  ├─ ProductionController│      └─ PersistenceInterface
  ├─ ShipmentController  │
  └─ MonitoringController┘
        (모두 Common 참조)
```
