# 구현 단계 계획 (Implementation Plan)

## 참고 문서

구현을 진행하는 모든 sub agent는 아래 문서를 우선 참고한다.

- 개발 규칙: `docs/rule/` 전체 (`commit-msg.md`, `development.md`, `test.md`)
- 요구사항: `docs/requirement/` 전체 (`top_requirement.md`, `constraints.md`, `module_list.md`, `modules/*.md`)
- 각 단계별 design 문서: `docs/design/modules/*.md` (단계별로 아래에 개별 명시)

모든 commit은 `docs/rule/commit-msg.md` 규칙을 따른다. 구현 단계에서는 주로 `[FEATURE]`(기능 구현), `[REFACTORING]`(리팩토링), `[FIX]`(버그 수정) prefix를 사용하며, 서로 다른 성격의 변경은 반드시 별도 commit으로 분리한다.

## 구현 원칙

1. **Bottom-up 순서**: module dependency graph(design 문서의 "Module Dependency" 참고)상 의존성이 없는 module부터 구현하여, 상위 module이 항상 이미 구현된 하위 module을 사용할 수 있도록 한다.
2. **Phase 내 병렬화**: 같은 Phase에 속한 module들은 서로 의존하지 않으므로 sub agent를 여러 개 띄워 동시에 구현할 수 있다.
3. **Phase당 4가지 역할의 sub agent를 병행 운용한다.**
   - **구현(Implement) agent**: 대상 module의 Public API를 design 문서대로 구현.
   - **검증(Verify/Test) agent**: 대상 module의 요구사항(`docs/requirement/modules/*.md`)과 constraint(`docs/requirement/constraints.md`) 충족 여부를 Unit Test로 검증.
   - **리팩토링(Refactoring) agent**: 구현 결과에 대해 CleanCode 관점(네이밍, 중복 제거, 책임 분리)에서 리팩토링 제안·적용. 기능 구현과 별도 commit(`[REFACTORING]`)으로 분리.
   - **코드 검증(Code Validation) agent**: 컴파일/빌드 성공 여부, 명세와의 불일치, 잠재적 버그 등을 review. 발견된 결함은 `[FIX]` commit으로 분리 처리.
4. **Phase 종료 조건**: 해당 Phase의 모든 module이 (1)빌드 성공, (2)Unit Test 통과, (3)code validation 이슈 없음 을 만족해야 다음 Phase로 진행한다.
5. Model 계층까지는 System Test 없이 Unit Test 위주로 검증하고, Controller/Application 계층부터는 `docs/rule/development.md`의 5번 항목(가능한 수준의 System Test 병행)에 따라 시나리오 기반 System Test를 함께 수행한다.

## Phase 0. 프로젝트 기반 준비

- **목표**: 구현 착수 전 빌드 환경을 정비한다. vcpkg 연동(`nlohmann-json`), 소스 디렉터리 구조(Model/View/Controller/Persistence/Common/Application) 생성, vcxproj/필터에 반영.
- **참고 design 문서**: `docs/design/modules/persistence_interface.md` (외부 라이브러리 의존 확인용)
- **병렬 작업**: 단일 agent로 충분 (병렬화 대상 아님). 완료 후 빈 스켈레톤 빌드가 성공하는지 확인.

## Phase 1. 기반 module (의존성 없음)

의존하는 module이 없는 두 module을 동시에 구현한다.

| 대상 module | 주요 design 문서 |
| --- | --- |
| Common | `docs/design/modules/common.md` |
| PersistenceInterface | `docs/design/modules/persistence_interface.md` |
| ConsoleView | `docs/design/modules/console_view.md` |

- **병렬 진행**: 위 3개 module은 서로 의존하지 않으므로 module당 구현 agent 1개씩 총 3개를 동시 진행할 수 있다. 각 module마다 검증/리팩토링/코드 검증 agent를 붙여 4-track으로 진행한다.
- **Phase 종료 조건**: `OrderStatus` enum, 채번/계산/시간 유틸(Common), `IRecordRepository`/`JsonFileRepository`(PersistenceInterface, nlohmann-json CRUD 자체 구현 포함), `ConsoleView`의 I/O API가 모두 Unit Test와 함께 완성.

## Phase 2. Model 계층

Phase 1의 Common, PersistenceInterface를 사용하는 3개 Model을 동시에 구현한다. Model 간 상호 의존은 없다.

| 대상 module | 주요 design 문서 | 주요 참고 요구사항 |
| --- | --- | --- |
| SampleModel | `docs/design/modules/sample_model.md` | `docs/requirement/modules/sample_model.md` |
| OrderModel | `docs/design/modules/order_model.md` | `docs/requirement/modules/order_model.md` |
| ProductionModel | `docs/design/modules/production_model.md` | `docs/requirement/modules/production_model.md`, `docs/requirement/constraints.md`(생산량/생산시간 계산, 수율 재적용 안함 규칙) |

- **병렬 진행**: module당 구현 agent 1개(총 3개) + 각 module별 검증/리팩토링/코드 검증 agent.
- **중점 검증 항목**
  - SampleModel: 시료 ID 중복 등록 거부, 재고 차감 실패 케이스.
  - OrderModel: 허용된 상태 전이 5종 외 전이 거부.
  - ProductionModel: `ceil(부족분/수율)` 계산, FIFO 순서 보장, 완료 판정(현재 시각 ≥ 완료 예정 시각) 로직.
- **Phase 종료 조건**: 3개 Model 모두 Unit Test 통과 및 `PersistenceInterface`를 통한 저장/조회 확인(재실행 후 데이터 유지 확인 포함).

## Phase 3. Controller 계층

Model 계층이 완성된 후 진행한다. 의존하는 Model 조합에 따라 두 그룹으로 나누어 병렬 진행한다.

**Group A — 단일/2-Model 의존 (선行 가능)**

| 대상 module | 주요 design 문서 | 주요 참고 요구사항 |
| --- | --- | --- |
| SampleController | `docs/design/modules/sample_controller.md` | `docs/requirement/modules/sample_controller.md` |
| OrderController | `docs/design/modules/order_controller.md` | `docs/requirement/modules/order_controller.md` |
| ShipmentController | `docs/design/modules/shipment_controller.md` | `docs/requirement/modules/shipment_controller.md` |
| MonitoringController | `docs/design/modules/monitoring_controller.md` | `docs/requirement/modules/monitoring_controller.md` |

**Group B — 3-Model 의존, cross-module 로직 포함 (Group A와 동시 진행 가능하나 통합 검증은 더 중점)**

| 대상 module | 주요 design 문서 | 주요 참고 요구사항 |
| --- | --- | --- |
| ApprovalController | `docs/design/modules/approval_controller.md` | `docs/requirement/modules/approval_controller.md` |
| ProductionController | `docs/design/modules/production_controller.md` | `docs/requirement/modules/production_controller.md` |

- **병렬 진행**: Group A 4개 + Group B 2개, 총 6개 Controller를 module당 구현 agent 1개씩 동시 진행. Group B는 여러 Model에 걸친 상태 전이가 핵심이므로 검증 agent가 `docs/requirement/constraints.md`의 상태 전이 규칙을 기준으로 통합 시나리오(승인→생산 큐 등록→생산 완료→출고) 테스트를 함께 작성한다.
- **Phase 종료 조건**: 6개 Controller 모두 Unit Test 통과. 특히 ApprovalController의 재고 충분/부족 분기, ProductionController의 명령 기반 완료 판정이 Model과 올바르게 연동되는지 확인.

## Phase 4. 통합 (Application / Composition Root)

| 대상 module | 주요 design 문서 |
| --- | --- |
| Application | `docs/design/modules/application.md` |

- **작업 내용**: Persistence → Model → Controller → ConsoleView 순으로 의존성을 연결(Composition Root)하고 메인 메뉴 루프를 구현한다.
- **병렬 진행**: 구현 agent 1개 + System Test agent(메인 메뉴 6개 기능 전체에 대한 end-to-end 시나리오 실행) + 코드 검증 agent를 동시 진행한다.
- **Phase 종료 조건**: `docs/requirement/top_requirement.md`의 핵심 요구사항 6개(시료 관리/주문 접수/승인·거절/생산 관리/출고 처리/모니터링)가 모두 콘솔 상에서 end-to-end로 동작.

## Phase 5. 전체 검증 및 마무리

- **목표**: module 단위 검증을 넘어 project 전체 관점의 CleanCode/Test/커밋 이력 정리를 수행한다. (`docs/rule/development.md` 6단계 UX/UI 다듬기는 선택 사항으로 이 Phase 이후 별도 진행)
- **참고 문서**: `docs/requirement/` 전체, `docs/design/modules/` 전체
- **병렬 진행**
  - System Test agent: `docs/requirement/requirements.pdf` p.10~23의 예시 UI 흐름을 기준으로 전체 시나리오(주문 접수 → 승인/거절 → 생산 → 출고 → 모니터링) 재검증.
  - 코드 전수 검증 agent: 전체 module의 dependency 방향이 design 문서와 일치하는지, 순환 의존이 없는지 점검.
  - 리팩토링 agent: 중복 코드, 네이밍 일관성 등 CleanCode 관점 최종 점검.
  - 커밋 이력 점검 agent: `docs/rule/commit-msg.md` 규칙 준수 여부(성격별 커밋 분리, prefix) 점검.
- **Phase 종료 조건**: 전체 빌드/테스트 통과, 위 4개 병렬 검증에서 발견된 이슈가 모두 해소.
