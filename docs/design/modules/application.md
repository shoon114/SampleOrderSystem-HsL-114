# Application Design

근거: `docs/requirement/modules/application.md`

## Module의 역할

프로그램 진입점(`main`)으로서 `PersistenceInterface` → Model → Controller → `ConsoleView` 순으로 객체를 생성·연결(Composition Root)하고, 메인 메뉴 루프를 실행한다. 메인 루프에서 `ConsoleView`의 I/O API로 사용자 입력을 받아 해당 Controller를 직접 호출하고, 결과를 다시 `ConsoleView`로 표시한다.

`main()`은 하나의 실행 파일(`SampleOrderSystem.vcxproj`)을 DEBUG/RELEASE 빌드 모드가 공유하며, `docs/rule/test.md` 규칙에 따라 아래와 같이 분기한다. (`_DEBUG`는 DEBUG 빌드에서만 정의됨)

```cpp
int main(int argc, char** argv) {
#ifdef _DEBUG
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS(); // GTest/GMock TC 실행
#else
    return app::Application().run(); // 실제 콘솔 애플리케이션 실행
#endif
}
```

## Module Public API

```cpp
namespace app {

class Application {
public:
    Application();

    // 초기화(Persistence -> Model -> Controller -> View 연결) 후 메인 메뉴 루프를 실행하고,
    // 종료 명령 입력 시 정상 종료한다.
    int run();
};

} // namespace app
```

## Module Dependency

- `persistence` — `JsonFileRepository` 생성
- `model` — `SampleModel`, `OrderModel`, `ProductionModel` 생성
- `controller` — `SampleController`, `OrderController`, `ApprovalController`, `ProductionController`, `ShipmentController`, `MonitoringController` 생성
- `view` — `ConsoleView` 생성
- `common` — 공용 타입/유틸
- (DEBUG 빌드) `gtest`/`gmock` — `_DEBUG` 조건 하에서만 `main()`에 의존

이 module만 위 module들을 모두 직접 생성(`new`)하며, 다른 module들은 서로를 직접 생성하지 않는다.
