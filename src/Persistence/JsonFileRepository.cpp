#include "JsonFileRepository.h"

#include <fstream>

#include <nlohmann/json.hpp>

namespace persistence {

namespace {

using json = nlohmann::json;

// FieldValue -> nlohmann::json 변환.
json fieldValueToJson(const FieldValue& value) {
    return std::visit(
        [](auto&& arg) -> json {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, std::monostate>) {
                return nullptr;
            } else {
                return arg;
            }
        },
        value);
}

// nlohmann::json -> FieldValue 변환.
FieldValue jsonToFieldValue(const json& value) {
    if (value.is_null()) {
        return std::monostate{};
    }
    if (value.is_boolean()) {
        return value.get<bool>();
    }
    if (value.is_number_integer() || value.is_number_unsigned()) {
        return value.get<long long>();
    }
    if (value.is_number_float()) {
        return value.get<double>();
    }
    if (value.is_string()) {
        return value.get<std::string>();
    }
    // 지원하지 않는 타입은 빈 값으로 처리한다.
    return std::monostate{};
}

json recordToJson(const Record& record) {
    json obj = json::object();
    for (const auto& [key, value] : record) {
        obj[key] = fieldValueToJson(value);
    }
    return obj;
}

Record jsonToRecord(const json& obj) {
    Record record;
    for (auto it = obj.begin(); it != obj.end(); ++it) {
        record[it.key()] = jsonToFieldValue(it.value());
    }
    return record;
}

} // namespace

JsonFileRepository::JsonFileRepository(std::filesystem::path filePath)
    : filePath_(std::move(filePath)) {
    if (filePath_.has_parent_path() && !filePath_.parent_path().empty()) {
        std::filesystem::create_directories(filePath_.parent_path());
    }
    if (!std::filesystem::exists(filePath_)) {
        std::ofstream ofs(filePath_);
        ofs << json::object().dump();
    }
}

namespace {

json loadRoot(const std::filesystem::path& filePath) {
    std::ifstream ifs(filePath);
    if (!ifs.is_open()) {
        return json::object();
    }
    json root;
    ifs >> root;
    if (!root.is_object()) {
        return json::object();
    }
    return root;
}

void saveRoot(const std::filesystem::path& filePath, const json& root) {
    std::ofstream ofs(filePath, std::ios::trunc);
    ofs << root.dump(2);
}

} // namespace

void JsonFileRepository::save(const std::string& id, const Record& record) {
    json root = loadRoot(filePath_);
    root[id] = recordToJson(record);
    saveRoot(filePath_, root);
}

std::optional<Record> JsonFileRepository::find(const std::string& id) const {
    json root = loadRoot(filePath_);
    auto it = root.find(id);
    if (it == root.end()) {
        return std::nullopt;
    }
    return jsonToRecord(it.value());
}

std::vector<Record> JsonFileRepository::findAll() const {
    json root = loadRoot(filePath_);
    std::vector<Record> records;
    records.reserve(root.size());
    for (auto it = root.begin(); it != root.end(); ++it) {
        records.push_back(jsonToRecord(it.value()));
    }
    return records;
}

void JsonFileRepository::remove(const std::string& id) {
    json root = loadRoot(filePath_);
    root.erase(id);
    saveRoot(filePath_, root);
}

} // namespace persistence
