# SampleController Design

근거: `docs/requirement/modules/sample_controller.md`

## Module의 역할

시료 관리 메뉴(등록/조회/검색)의 입력값을 검증한 뒤 `SampleModel`에 위임하고, `Application`/`ConsoleView`가 표시할 수 있는 형태의 결과를 반환한다.

## Module Public API

```cpp
namespace controller {

struct RegisterSampleRequest {
    common::SampleId id;
    std::string name;
    double avgProductionMinutes; // 단위: 분
    double yieldRate;
};

struct RegisterSampleResult {
    bool success;
    std::string errorMessage; // success == false 일 때만 유효
};

class SampleController {
public:
    explicit SampleController(std::shared_ptr<model::SampleModel> sampleModel);

    // 검증 항목: ID 중복, 수율 범위(0 초과 1 이하), 평균 생산시간(0보다 큰 값).
    RegisterSampleResult registerSample(const RegisterSampleRequest& request);

    std::vector<model::Sample> getSampleList() const;
    std::vector<model::Sample> searchSamples(const std::string& keyword) const;
};

} // namespace controller
```

## Module Dependency

- `model` — `SampleModel`, `Sample`
- `common` — `SampleId`
