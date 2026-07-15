# SampleModel Design

근거: `docs/requirement/modules/sample_model.md`

## Module의 역할

시료(Sample)의 속성 정보(ID, 이름, 평균 생산시간, 수율)와 현재 재고 수량을 관리한다.

## Module Public API

```cpp
namespace model {

struct Sample {
    common::SampleId id;
    std::string name;
    double avgProductionMinutes; // 단위: 분
    double yieldRate;            // 0 초과 1 이하
    int stockQty;
};

class SampleModel {
public:
    explicit SampleModel(std::shared_ptr<persistence::IRecordRepository> repository);

    // 시료 ID 중복 시 false 반환.
    bool registerSample(const Sample& sample);

    std::vector<Sample> getAllSamples() const;
    std::optional<Sample> findById(const common::SampleId& id) const;

    // 이름 등 속성으로 검색.
    std::vector<Sample> searchByName(const std::string& keyword) const;

    // 재고 차감. 재고 부족 시 false 반환하고 재고를 변경하지 않는다.
    bool decreaseStock(const common::SampleId& id, int qty);

    // 재고 증가(생산 완료 반영). 수율을 재적용하지 않고 qty 전량 반영.
    void increaseStock(const common::SampleId& id, int qty);
};

} // namespace model
```

## Module Dependency

- `common` — `SampleId` 타입
- `persistence` — `IRecordRepository`를 통한 데이터 저장/조회
