# Phase 1. Common / PersistenceInterface / ConsoleView - 진행 보고서

## 대상 module

- Common (`docs/design/modules/common.md`, `docs/requirement/modules/common.md`)
- PersistenceInterface (`docs/design/modules/persistence_interface.md`, `docs/requirement/modules/persistence_interface.md`)
- ConsoleView (`docs/design/modules/console_view.md`, `docs/requirement/modules/console_view.md`)

공통 참고: `docs/requirement/constraints.md`, `docs/rule/development.md`, `docs/rule/test.md`, `docs/implement/plan.md`(Phase 1 절)

3개 module은 서로 의존하지 않아 coder 3개를 병렬로 진행했다. 사용자 지시에 따라 **coder가 각 module 구현을 완료하는 즉시 module 단위로 commit**했다.

## coder 결과 요약

| module | commit | 내용 |
| --- | --- | --- |
| Common | `99d8f41` | `OrderStatus` enum, `IdGenerator::nextOrderId`(같은 날짜 이어채번), `ProductionCalculator::calcActualProductionQty`(ceil 방어 로직 포함)/`calcTotalProductionMinutes`, `TimeUtil::now`/`calcExpectedCompletion` 구현. 다른 module 의존 없음. |
| PersistenceInterface | `01d2e7a` | `FieldValue`/`Record` 타입, `IRecordRepository` 추상 인터페이스, `JsonFileRepository` 구현. `nlohmann::json`은 `.cpp`에만 사용, 헤더에 노출하지 않음. |
| ConsoleView | `680ecfa` | `showMessage`/`showTable`/`promptMenuSelection`/`promptText`/`promptInt`/`promptConfirm` 구현. 생성자에서 콘솔 UTF-8 코드페이지 설정. |

각 commit 시점마다 격리/누적 MSBuild 빌드로 성공을 확인했다.

## unittester 결과 요약

| module | commit | TC 결과 |
| --- | --- | --- |
| Common | `a6a1c6c` | 20개 TC, 20/20 PASS (OrderStatus 값 개수, 채번 규칙 다수 케이스, ceil 계산 경계값 방어, 시간 계산) |
| PersistenceInterface | `75ac057` | 11개 TC, 11/11 PASS (CRUD, FieldValue 왕복, **재실행 후 데이터 유지** 포함) |
| ConsoleView | `3c44723` | 21개 TC, 21/21 PASS (표 정렬/한글 표시폭, 재입력 로직, Y/N 프롬프트) |

DEBUG 빌드 진입점 분기(`main.cpp`가 `_DEBUG`에서 `RUN_ALL_TESTS()` 실행)는 별도 `[TESTING]` commit(`8fb841f`)으로 분리했다. 전체 스위트 52/52 PASS.

## validator 결과 요약 — 1차 FAIL

- API 일치성, 요구사항 충족, Debug/Release 빌드, GTest 52/52 실행 결과는 모두 PASS.
- **FAIL 1건**: `src/View/ConsoleView.h`/`.cpp`가 BOM 없는 UTF-8로 저장되어 MSVC가 codepage 949로 잘못 해석 → 컴파일된 실행 파일에 내장된 일부 한글 문자열 리터럴이 `?`(0x3F)로 손상됨을 실제 바이너리 바이트 비교로 확인. `ConsoleViewTest.cpp`는 이 손상을 우회(반복 횟수만 비교)하고 있어 실제로는 검증되지 않고 있었음.
- validator는 코드를 직접 수정하지 않고 조치안(BOM 추가 또는 `/utf-8` 전역 옵션 적용)만 제안.

## 사용자 결정 및 FIX

- 사용자가 "BOM 추가" 대신 **"프로젝트 전체 `/utf-8` 컴파일 옵션 적용"** 방식(옵션 B)을 선택.
- coder에게 수정 지시 → `[FIX]` commit `eefb210`:
  - vcxproj 4개 구성(Debug/Release x Win32/x64) `ClCompile`에 `/utf-8` 옵션 일괄 적용.
  - `ConsoleViewTest.cpp` 1개 파일에 개별로 걸려 있던 임시 `/utf-8` 옵션 제거(중복 정리).
  - 손상을 우회하던 `ConsoleViewTest.cpp`의 재입력 안내 문자열 비교 로직을 제거하고, 실제 전체 문자열 정확 비교로 복원.
  - 빌드 결과: Debug/Release x64 모두 0 경고(C4819 사라짐)/0 오류, GTest 52/52 PASS.
  - 컴파일된 바이너리에서 문제였던 한글 문자열 4종의 올바른 UTF-8 바이트 시퀀스 존재를 실측으로 재확인.
- **사용자 지시에 따라 이 FIX에 대한 validator/unittester 재검증은 생략**했다.

## 최종 판정

- coder → unittester 단계: PASS
- validator 1차 검증: FAIL (한글 인코딩 손상) → 사용자 지정 방식으로 FIX 완료
- FIX에 대한 재검증: **사용자 지시로 생략(skip)**

Phase 1은 FIX commit까지 반영된 상태로 종료한다. 재검증을 생략했으므로, 이후 Phase(Model 계층 등)에서 ConsoleView를 실제로 사용하는 시점에 이상 여부가 재확인될 수 있음을 참고할 것.

## Commit 이력 (module 단위)

1. `99d8f41` [FEATURE] common: OrderStatus/채번/생산량 계산/시간 유틸 구현
2. `01d2e7a` [FEATURE] persistence: IRecordRepository/JsonFileRepository 구현
3. `680ecfa` [FEATURE] console_view: ConsoleView 콘솔 입출력 API 구현
4. `8fb841f` [TESTING] application: DEBUG 빌드 GTest/GMock 실행 진입점 추가
5. `a6a1c6c` [TESTING] common: OrderStatus/IdGenerator/ProductionCalculator/TimeUtil GTest 추가
6. `75ac057` [TESTING] persistence: JsonFileRepository GTest 추가
7. `3c44723` [TESTING] console_view: ConsoleView GTest 추가
8. `eefb210` [FIX] console_view: /utf-8 컴파일 옵션 전역 적용으로 한글 문자열 손상 수정

## 참고 (skip된 절차)

- refactor 단계: 사용자 지시로 이번 Phase에서는 생략.
- FIX 이후 validator/unittester 재검증: 사용자 지시로 생략.
