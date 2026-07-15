#pragma once

// PersistenceInterface module
// 근거: docs/design/modules/persistence_interface.md
//
// 레코드 저장소 추상 인터페이스. SampleModel/OrderModel/ProductionModel은
// 이 인터페이스에만 의존하며, 구체적인 저장 방식(JSON 파일 등)에 의존하지 않는다.

#include <optional>
#include <string>
#include <vector>

#include "RecordTypes.h"

namespace persistence {

class IRecordRepository {
public:
    virtual ~IRecordRepository() = default;

    // id를 key로 record를 저장(신규 생성 또는 갱신)한다.
    virtual void save(const std::string& id, const Record& record) = 0;

    // id에 해당하는 record를 조회한다. 없으면 std::nullopt를 반환한다.
    virtual std::optional<Record> find(const std::string& id) const = 0;

    // 저장된 모든 record를 반환한다.
    virtual std::vector<Record> findAll() const = 0;

    // id에 해당하는 record를 삭제한다. 존재하지 않으면 아무 동작도 하지 않는다.
    virtual void remove(const std::string& id) = 0;
};

} // namespace persistence
