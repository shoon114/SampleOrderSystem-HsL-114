#pragma once

// SampleModel module
// 근거: docs/design/modules/sample_model.md
//
// 시료(Sample)의 속성 정보와 현재 재고 수량을 관리한다.

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Common/Common.h"
#include "Persistence/IRecordRepository.h"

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

private:
    static persistence::Record toRecord(const Sample& sample);
    static Sample fromRecord(const persistence::Record& record);

    std::shared_ptr<persistence::IRecordRepository> repository_;
};

} // namespace model
