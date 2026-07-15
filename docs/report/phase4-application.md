# Phase 4. 통합 (Application / Composition Root) - 진행 보고서

## 대상 module

- Application (`docs/design/modules/application.md`, `docs/requirement/modules/application.md`)

## 참고 문서

`docs/requirement/top_requirement.md`, `docs/design/modules/console_view.md`, 6개 Controller 헤더(`src/Controller/*.h`), 3개 Model 헤더, `docs/rule/test.md`

## 사용자 지시에 따른 이번 Phase 진행 방식

- **필요한 구현만 수행**: coder 1명으로 `app::Application` Composition Root 및 메인 메뉴 루프만 구현.
- **바로 System Test 진행**: 별도 unittester 없이(Application 자체는 GTest 대상이 아니라 Composition Root/메인 루프이므로) RELEASE 빌드 후 곧바로 System Test 수행.
- **이번 Phase 검증은 RELEASE 빌드 & 동작 확인만**: DEBUG 빌드/유닛테스트 재실행은 수행하지 않았다.
- System Test에서 fail 발견 시 coder에게 즉시 수정 지시하기로 했으나, **이번 Phase에서는 fail이 발견되지 않아 수정 루프가 실행되지 않았다.**

## coder 결과 요약

**commit `434efcc`** [FEATURE] application: Composition Root 및 메인 메뉴 루프 구현

- `src/Application/Application.h`/`.cpp`: `app::Application` 클래스.
  - 생성자: `data/samples.json`, `data/orders.json`, `data/production.json` 3개의 독립된 `JsonFileRepository` 생성 → `SampleModel`/`OrderModel`/`ProductionModel` 생성 → 6개 Controller(Sample/Order/Approval/Production/Shipment/Monitoring) 생성 → `ConsoleView` 생성(Composition Root).
  - `run()`: 시료 관리 / 주문 접수 / 주문 승인·거절 / 생산 관리 / 출고 처리 / 모니터링 / 종료의 메인 메뉴 루프.
- `src/Application/main.cpp`: RELEASE 분기를 `app::Application().run()` 호출로 교체(DEBUG 분기의 `RUN_ALL_TESTS()`는 유지).
- 실행 시 생성되는 `data/`는 `.gitignore`에 추가.
- coder는 지시에 따라 프로젝트 전체 빌드는 하지 않고 `.cpp` 단독 컴파일로만 자체 확인했다.

## RELEASE 빌드 결과

- `MSBuild /p:Configuration=Release /p:Platform=x64 /t:Rebuild` — **0 오류**로 성공. Phase 1~4 전체 소스(Common/Persistence/View/Model/Controller/Application 및 각 Test 파일 — Release에서도 컴파일은 되나 `#ifdef _DEBUG`로 테스트 코드 자체는 비어있음)가 함께 정상 빌드됨을 확인했다(Phase 3 이후 최초의 전체 프로젝트 Rebuild).

## System Test 결과 (RELEASE 빌드 기준 실제 콘솔 입출력)

**최종 판정: PASS**

단일 콘솔 세션에서 시나리오 B(재고 부족) → 생산 완료 대기 → 시나리오 A(재고 충분)를 이어서 수행:

1. 시료 등록 성공/실패(ID 중복, 수율 범위 밖, 평균 생산시간 0) 메시지 정확히 출력 — PASS
2. 존재하지 않는 시료 ID/수량 0 주문 접수 실패 메시지 정확 — PASS
3. **재고 부족 승인**: PRODUCING 전환 + 생산 큐 등록, 생산 관리 메뉴에서 진행 중 항목(부족수량/실생산수량/총생산시간/시작·완료예정시각)이 정확히 표시됨 — PASS
4. 생산 완료 판정(실제 wall-clock 대기 후 재조회) 후 CONFIRMED 전환, 재고 반영 — PASS
5. **재고 충분 승인**: 즉시 CONFIRMED 전환(생산 큐 미등록) — PASS
6. 출고 처리(CONFIRMED→RELEASE) 및 목록에서 순차 제거 — PASS
7. 모니터링: 상태별 건수(RESERVED/CONFIRMED/PRODUCING/RELEASE), 재고 현황(여유/부족/고갈 판정) 정확 — PASS
8. 정상 종료(메뉴 7) 시 exit code 0 — PASS
9. `data/*.json` 파일 내용이 콘솔에 표시된 최종 상태(주문 상태 RELEASE, 생산 큐 비어있음, 재고 수량)와 정확히 일치 — PASS

발견된 fail 없음. systemtester가 테스트 후 `data/` 디렉터리를 정리하여 `git status` clean 상태를 유지했다.

## 최종 판정

- coder: PASS (구현 완료, 단독 컴파일 확인)
- RELEASE 빌드: PASS (0 오류, Phase 1~4 전체 통합 빌드 성공)
- System Test: **PASS** — `docs/requirement/top_requirement.md`의 핵심 요구사항 6개(시료 관리/주문 접수/승인·거절/생산 관리/출고 처리/모니터링)가 모두 콘솔 상에서 end-to-end로 정상 동작함을 확인했다.
- fail 발견에 따른 coder 재수정 루프: **실행되지 않음**(fail 없음)

Phase 4 종료 조건(핵심 요구사항 6개의 end-to-end 콘솔 동작)을 충족했다.

## Commit 이력

1. `434efcc` [FEATURE] application: Composition Root 및 메인 메뉴 루프 구현

## 참고 (이번 Phase에서 생략/미수행된 절차)

- unittester: Application은 Composition Root 특성상 별도 GTest 대상으로 지정하지 않음(사용자 지시 - "필요한 구현만" + "바로 system test").
- validator, refactor: 지시되지 않아 수행하지 않음.
- DEBUG 빌드/기존 유닛테스트 재실행: 사용자 지시로 이번 Phase에서는 RELEASE 빌드/동작 확인만 수행. Phase 5(전체 검증)에서 DEBUG 빌드 및 전체 유닛테스트 재확인이 필요하다.
