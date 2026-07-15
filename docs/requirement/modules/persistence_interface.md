# PersistenceInterface (추가 module)

page.10~22 명세에는 영속성에 대한 언급이 없으나, 사용자와의 협의(2026-07-15)에 따라 본 project에서도 JSON 파일 기반 데이터 영속성을 도입하기로 확정하여 아래 요구사항을 정의한다.

## 역할

각 Model(`SampleModel`, `OrderModel`, `ProductionModel`)이 데이터를 저장/조회할 때 사용하는 저장소 접근을 추상화한다. Model은 이 인터페이스만 의존하며, 저장 방식(JSON 파일)의 구체적인 구현에 직접 의존하지 않는다.

## 요구사항

1. **저장 형식**: JSON 파일을 데이터베이스로 사용한다.
2. **외부 라이브러리**: JSON 직렬화/역직렬화에는 vcpkg로 설치한 `nlohmann-json` 라이브러리를 사용한다.
3. **CRUD API**: 레코드 단위의 Create/Read/Update/Delete API는 `nlohmann-json`이 제공하는 기능(파싱/직렬화)만 활용하고, 파일 입출력 및 CRUD 로직 자체는 내부에서 직접 구현한다.
4. **책임 범위**: `nlohmann-json` 등 외부 라이브러리 의존성은 이 module 내부로 캡슐화하고, 상위 Model에는 라이브러리 타입이 노출되지 않도록 한다.
5. Model별 데이터(시료/주문/생산 큐)를 각각 독립된 JSON 파일 혹은 논리적으로 구분된 저장 단위로 관리할 수 있어야 한다. (세부 파일 구조는 module 설계 단계에서 결정)
