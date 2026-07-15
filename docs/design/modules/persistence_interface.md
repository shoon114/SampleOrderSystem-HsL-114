# PersistenceInterface Design

근거: `docs/requirement/modules/persistence_interface.md`

## Module의 역할

`SampleModel`, `OrderModel`, `ProductionModel`이 데이터를 저장/조회할 때 사용하는 저장소 접근을 추상화한다. JSON 파일 저장 및 `nlohmann-json` 라이브러리 의존성은 이 module 내부로 캡슐화하며, 상위 Model에는 `nlohmann::json` 타입을 노출하지 않는다.

## Module Public API

```cpp
namespace persistence {

// nlohmann::json 타입을 상위로 노출하지 않기 위한 필드 값 추상화.
using FieldValue = std::variant<std::monostate, bool, long long, double, std::string>;

// 하나의 레코드(엔티티)를 key-value 필드 집합으로 표현.
using Record = std::map<std::string, FieldValue>;

// 레코드 저장소 추상 인터페이스. Model은 이 인터페이스에만 의존한다.
class IRecordRepository {
public:
    virtual ~IRecordRepository() = default;

    virtual void save(const std::string& id, const Record& record) = 0;
    virtual std::optional<Record> find(const std::string& id) const = 0;
    virtual std::vector<Record> findAll() const = 0;
    virtual void remove(const std::string& id) = 0;
};

// JSON 파일 기반 구현체. nlohmann::json은 이 클래스 내부(.cpp)에서만 사용한다.
class JsonFileRepository : public IRecordRepository {
public:
    explicit JsonFileRepository(std::filesystem::path filePath);

    void save(const std::string& id, const Record& record) override;
    std::optional<Record> find(const std::string& id) const override;
    std::vector<Record> findAll() const override;
    void remove(const std::string& id) override;
};

} // namespace persistence
```

- `SampleModel`/`OrderModel`/`ProductionModel`은 각각 독립된 `JsonFileRepository` 인스턴스(별도 파일 경로)를 주입받아 사용한다.
- Model은 자신의 도메인 구조체(Sample/Order/ProductionItem)와 `Record` 간의 상호 변환 책임을 가진다.

## Module Dependency

- 외부 라이브러리: `nlohmann-json` (vcpkg) — `JsonFileRepository`의 구현부(.cpp)에서만 사용, public API에는 노출되지 않는다.
- 표준 라이브러리: `<filesystem>`
