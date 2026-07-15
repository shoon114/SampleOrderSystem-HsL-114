#pragma once

// PersistenceInterface module
// 근거: docs/design/modules/persistence_interface.md
//
// JSON 파일 기반 IRecordRepository 구현체. nlohmann::json에 대한 의존성은
// JsonFileRepository.cpp 내부에서만 사용하며, 이 헤더에는 노출하지 않는다.

#include <filesystem>
#include <string>

#include "IRecordRepository.h"

namespace persistence {

class JsonFileRepository : public IRecordRepository {
public:
    explicit JsonFileRepository(std::filesystem::path filePath);

    void save(const std::string& id, const Record& record) override;
    std::optional<Record> find(const std::string& id) const override;
    std::vector<Record> findAll() const override;
    void remove(const std::string& id) override;

private:
    std::filesystem::path filePath_;
};

} // namespace persistence
