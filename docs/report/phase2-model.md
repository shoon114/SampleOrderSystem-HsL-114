# Phase 2. Model 계층 (SampleModel / OrderModel / ProductionModel) - 진행 보고서

## 대상 module

- SampleModel (`docs/design/modules/sample_model.md`, `docs/requirement/modules/sample_model.md`)
- OrderModel (`docs/design/modules/order_model.md`, `docs/requirement/modules/order_model.md`)
- ProductionModel (`docs/design/modules/production_model.md`, `docs/requirement/modules/production_model.md`, `docs/requirement/constraints.md`)

3개 module은 Phase 1의 Common/PersistenceInterface에만 의존하고 서로 의존하지 않아 coder 3개를 병렬로 진행했다. 사용자 지시에 따라 이번 Phase는 다음과 같이 진행했다:
- coder는 module 완료 즉시 module 단위 commit (Phase 1과 동일 방식 유지)
- **unittester는 Phase 전체에 대해 1회만 실행**(module별 반복 실행 없음)
- **validator는 이번 Phase에서 생략(skip)**
- **refactor는 이번 Phase에서 생략(skip)**
- **systemtester는 Phase 전체에 대해 1회만 실행**

## coder 결과 요약

| module | commit | 내용 |
| --- | --- | --- |
| SampleModel | `cba6cfd` | `Sample` 구조체, `registerSample`(ID 중복 시 false)/`getAllSamples`/`findById`/`searchByName`/`decreaseStock`(부족 시 false, 재고 미변경)/`increaseStock`(수율 재적용 없이 qty 전량 반영) |
| OrderModel | `de79152` | `Order` 구조체, `createOrder`(저장소의 기존 주문 ID 조회 후 `IdGenerator::nextOrderId`로 채번), 5개 상태 전이 함수(명시된 (from,to) 쌍만 허용, 그 외 false) |
| ProductionModel | `2e783b6` | `ProductionItem` 구조체, `enqueue`(shortageQty/ceil 계산/수율 1회만 적용/완료예정시각 계산, 큐 상태에 따라 즉시 IN_PROGRESS 또는 WAITING), `checkAndCompleteProduction`(시각 비교 판정, FIFO로 다음 항목 시작), `getCurrentItem`/`getWaitingQueue` |

각 commit 시점마다 격리/누적 MSBuild 빌드로 성공을 확인했다.

## unittester 결과 요약 (Phase 전체 1회)

| module | commit | TC 결과 |
| --- | --- | --- |
| SampleModel | `6055b97` | 13개 TC, PASS (등록/조회/검색, ID 중복 거부, 재고 차감 성공/실패, 재고 증가 수율 미적용, 재실행 후 데이터 유지) |
| OrderModel | `52ae15b` | 21개 TC, PASS (채번 재실행 시나리오, 5개 정상 전이, 허용되지 않은 전이 조합 다수, 존재하지 않는 ID 처리) |
| ProductionModel | `332f8fc` | 14개 TC, PASS (ceil 계산 constraints.md 예시 포함, FIFO 순서, 완료 판정 시각 비교, 재시작 후 시퀀스 유지) |

전체 스위트(Phase 1 포함) **100/100 PASS**, 회귀 없음.

## validator — 이번 Phase에서 생략

사용자 지시로 validator는 수행하지 않았다. Phase 1에서 발견된 것과 유사한 잠재 이슈(예: 신규 소스 파일의 인코딩 등)가 이번 Phase의 신규 파일에도 있을 수 있으나 별도로 검증되지 않았음을 참고할 것.

## systemtester 결과 요약 (Phase 전체 1회)

원래 계획(`docs/implement/plan.md`)상 Model 계층까지는 System Test 없이 Unit Test 위주로 검증하도록 되어 있으나, 사용자 지시로 이번 Phase에서 1회 수행했다. Controller/Application 계층이 아직 없어 콘솔 메뉴 기반 end-to-end 시나리오는 구성 자체가 불가능한 상태임을 감안하여, systemtester가 실질적으로 가능한 범위를 판단해 검증했다.

| 검증 항목 | 결과 |
| --- | --- |
| RELEASE 빌드(Release\|x64) | PASS |
| RELEASE 실행 파일 실행/exit code | PASS (현재 임시 진입점 "Hello, SampleOrderSystem" 동작 확인) |
| DEBUG 빌드 + 기존 GTest 회귀 확인 | PASS (100/100) |
| Model 계층의 object-instance 재오픈 시 데이터 유지(기존 GTest) | PASS (재확인) |
| **실제 OS 프로세스 재시작 기준 데이터 영속성**(별도 프로세스로 write/read) | PASS — SampleModel+JsonFileRepository가 실제 프로세스 재시작 후에도 파일 기반 데이터를 정확히 유지함을 프로젝트 외부 scratchpad에서 실제 실행 파일을 빌드해 실측 확인 |
| 콘솔 메뉴 기반 end-to-end 시나리오(주문 접수→승인/거절→생산→출고→모니터링) | **N/A** — Controller/Application(Composition Root) 미구현으로 검증 대상 자체가 존재하지 않음 |

systemtester는 프로젝트 트리 안에는 어떤 임시 코드도 남기지 않았고(검증용 코드는 프로젝트 외부 scratchpad에서만 빌드/실행), `git status`는 깨끗한 상태를 유지했다.

## 최종 판정

- coder → unittester: **PASS** (100/100)
- validator: 사용자 지시로 생략
- systemtester: 현재 Phase(Model 계층)에서 검증 가능한 항목은 모두 **PASS**. 콘솔 end-to-end 시나리오는 Controller/Application 계층 구현 후 **재수행 필요**(N/A로 남김, 실패 아님).

Phase 2는 위 범위 내에서 종료한다.

## Commit 이력 (module 단위)

1. `cba6cfd` [FEATURE] sample_model
2. `de79152` [FEATURE] order_model
3. `2e783b6` [FEATURE] production_model
4. `6055b97` [TESTING] sample_model
5. `52ae15b` [TESTING] order_model
6. `332f8fc` [TESTING] production_model

## 참고 (skip/제한된 절차)

- refactor 단계: 사용자 지시로 생략.
- validator: 사용자 지시로 생략 — Phase 1처럼 인코딩 등 잠재 이슈가 있을 수 있으나 미검증 상태.
- systemtester: Controller/Application 미구현으로 콘솔 E2E 시나리오는 N/A. Phase 3(Controller) 및 Phase 4(Application) 완료 후 반드시 재수행이 필요하다.
