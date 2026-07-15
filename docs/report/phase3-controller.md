# Phase 3. Controller 계층 - 진행 보고서

## 대상 module

**Group A (단일/2-Model 의존)**
- SampleController (`docs/design/modules/sample_controller.md`, `docs/requirement/modules/sample_controller.md`)
- OrderController (`docs/design/modules/order_controller.md`, `docs/requirement/modules/order_controller.md`)
- ShipmentController (`docs/design/modules/shipment_controller.md`, `docs/requirement/modules/shipment_controller.md`)
- MonitoringController (`docs/design/modules/monitoring_controller.md`, `docs/requirement/modules/monitoring_controller.md`)

**Group B (3-Model 의존, cross-module 로직 포함)**
- ApprovalController (`docs/design/modules/approval_controller.md`, `docs/requirement/modules/approval_controller.md`)
- ProductionController (`docs/design/modules/production_controller.md`, `docs/requirement/modules/production_controller.md`)

공통 참고: `docs/requirement/constraints.md`, `docs/rule/development.md`, `docs/rule/test.md`, `docs/implement/plan.md`(Phase 3 절)

## 사용자 지시에 따른 이번 Phase 진행 방식

- 6개 Controller coder를 병렬로 진행, **coder가 module 완료 즉시 module 단위 commit**(Phase 1/2와 동일 관례 유지).
- **DEBUG/RELEASE 빌드는 Phase 내 가장 마지막에 필요한 시점에 1회만 수행**하기로 하여, 각 coder에게는 프로젝트 전체 Rebuild 대신 `cl.exe` 단독 컴파일로만 자체 검증하도록 지시했다.
- **validator, refactor 단계는 이번 Phase에서 생략(skip)**.
- unittester는 Phase 전체(6개 module + Group B 통합 시나리오)에 대해 1회만 실행.
- 이후 사용자 지시로 **최종 DEBUG/RELEASE 빌드 및 System Test는 이번 Phase에서 생략하고 Phase 4에서 수행**하기로 변경되었다. 따라서 이번 보고서 시점까지 프로젝트 전체 단위의 Rebuild는 수행되지 않았다(각 module의 단독 컴파일 확인과, unittester가 프로젝트 외부에서 구성한 standalone 빌드로 실행 검증만 이루어짐).

## coder 결과 요약

| module | commit | 내용 |
| --- | --- | --- |
| OrderController | `cce5e74` | sampleId 존재/quantity>0 검증 후 `OrderModel::createOrder` 위임(재고 확인/차감 없음) |
| MonitoringController | `7d6ed31` | 상태별 건수 집계(REJECTED 제외), 재고 수준 판정(재고==0→Depleted, 재고<총주문→Shortage, 그 외→Sufficient. 경계값(재고==총주문, 0 아님)은 요구사항에 명시 없어 Sufficient로 보수적 처리) |
| ShipmentController | `8494acb` | CONFIRMED 목록 조회, CONFIRMED→RELEASE 위임 |
| ApprovalController | `baed510` | RESERVED 목록 조회, 재고 충분(차감+CONFIRMED)/부족(생산 큐 등록+PRODUCING) 분기, reject 위임. 유효성 확인 후에만 Model 상태 변경 |
| SampleController | `d02959d` | 수율 범위/평균 생산시간 검증 후 `SampleModel::registerSample` 위임(ID 중복 포함) |
| ProductionController | `f28b8f7` | 호출 시점 완료 판정→`OrderModel`(PRODUCING→CONFIRMED)/`SampleModel`(수율 재적용 없는 재고 증가) 반영 후 현황 스냅샷 반환 |

각 coder는 단독 컴파일(`cl.exe /c`)로 자체 검증했으며, 프로젝트 전체 Rebuild는 수행하지 않았다(방침에 따름).

## unittester 결과 요약 (Phase 전체 1회)

| module | commit | TC 수 |
| --- | --- | --- |
| SampleController | `df9b85d` | 12 |
| OrderController | `18eeb37` | 5 |
| ShipmentController | `f033b9f` | 6 |
| MonitoringController | `5f35781` | 8 |
| ApprovalController | `41760c8` | 9 |
| ProductionController | `8cfda0c` | 4 |
| Group B 통합 시나리오(Approval→Production→Shipment) | `9627d0d` | 1 |

**합계 45개 TC.** unittester는 프로젝트 전체 Rebuild를 하지 않는 방침에 따라, 실제 소스 파일들을 모아 프로젝트 외부(standalone)에서 별도로 컴파일/링크한 실행 파일로 **45/45 전부 통과**를 확인했다(project `.vcxproj`/`.sln`을 통한 빌드는 아님).

통합 시나리오 테스트는 동일한 Model 인스턴스를 공유하는 ApprovalController + ProductionController + ShipmentController로 다음을 검증했다: 재고 부족 승인(PRODUCING 전환·생산 큐 등록) → `ProductionController::getStatus`로 생산 완료 처리(CONFIRMED 전환·수율 재적용 없는 재고 반영) → `ShipmentController::release`로 출고(RELEASE 전환).

부수적으로 unittester가 `SampleOrderSystem.vcxproj.filters`에서 6개 Controller 구현 파일의 `ClCompile` 필터 항목이 누락되어 있던 것(orchestrator의 module commit 분리 작업 중 발생한 cosmetic 누락, 빌드 자체에는 영향 없음)을 발견해 함께 수정했다(`df9b85d` commit에 포함).

## validator, refactor — 이번 Phase에서 생략

사용자 지시로 두 단계 모두 수행하지 않았다. Phase 1에서 발견된 것과 유사한 잠재 이슈(예: 신규 소스 파일의 인코딩 등)가 이번 Phase의 신규 파일에도 있을 수 있으나 미검증 상태임을 참고할 것.

## 최종 DEBUG/RELEASE 빌드 및 System Test — 이번 Phase에서 생략

원래 계획은 Phase 마지막에 프로젝트 전체 DEBUG/RELEASE 빌드를 1회 수행하는 것이었으나, 사용자 지시로 **이번 Phase에서는 생략하고 Phase 4(Application/Composition Root)에서 System Test와 함께 수행**하기로 변경되었다. 따라서:
- 6개 Controller + 7개 테스트 파일을 포함한 프로젝트 전체의 실제 `.vcxproj` 기준 Rebuild는 아직 수행되지 않았다.
- Phase 4 진행 시 가장 먼저 전체 Rebuild(DEBUG/RELEASE)로 Phase 2까지의 기존 코드와 Phase 3 신규 코드가 함께 정상 빌드되는지 확인이 필요하다.

## 최종 판정

- coder: 6개 module 모두 단독 컴파일 확인 완료, module 단위 commit 완료
- unittester: 45/45 PASS(standalone 빌드 기준), Group B 통합 시나리오 포함
- validator/refactor: 생략
- 최종 프로젝트 전체 빌드/System Test: **Phase 4로 이월**

## Commit 이력

1. `cce5e74` [FEATURE] order_controller
2. `7d6ed31` [FEATURE] monitoring_controller
3. `8494acb` [FEATURE] shipment_controller
4. `baed510` [FEATURE] approval_controller
5. `d02959d` [FEATURE] sample_controller
6. `f28b8f7` [FEATURE] production_controller
7. `df9b85d` [TESTING] sample_controller (+ filters 누락 수정)
8. `18eeb37` [TESTING] order_controller
9. `f033b9f` [TESTING] shipment_controller
10. `5f35781` [TESTING] monitoring_controller
11. `41760c8` [TESTING] approval_controller
12. `8cfda0c` [TESTING] production_controller
13. `9627d0d` [TESTING] Group B 통합 시나리오

## 참고 (skip/이월된 절차)

- validator, refactor: 사용자 지시로 생략.
- 프로젝트 전체 DEBUG/RELEASE Rebuild 및 System Test: Phase 4에서 수행 예정.
