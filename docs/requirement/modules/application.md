# Application (추가 module, Composition Root)

`docs/requirement/requirements.pdf` p.10~11 을 근거로 도출한 요구사항이다.

## 역할

프로그램의 진입점(`main`)으로서, 각 module의 객체를 생성하고 의존성을 연결하며 메인 메뉴 루프를 실행한다.

## 요구사항

1. **초기화**
   - `PersistenceInterface` 구현체를 생성하고, 이를 이용해 `SampleModel`/`OrderModel`/`ProductionModel`을 생성한다.
   - 각 Controller(`SampleController`, `OrderController`, `ApprovalController`, `ProductionController`, `ShipmentController`, `MonitoringController`)를 생성하고 필요한 Model을 주입한다.
   - `ConsoleView`를 생성하고 Controller들을 연결한다.
2. **메인 루프**
   - `ConsoleView`를 통해 메인 메뉴를 표시하고 사용자 선택을 입력받아, 해당 Controller를 호출하는 루프를 반복 실행한다.
   - 종료 명령 입력 시 루프를 종료하고 프로그램을 정상 종료한다.
3. Model/View/Controller/PersistenceInterface 간의 구체적인 의존관계 생성은 이 module에서만 이루어지며, 각 module은 서로를 직접 `new`하지 않는다.
