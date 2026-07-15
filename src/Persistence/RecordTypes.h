#pragma once

// PersistenceInterface module
// 근거: docs/design/modules/persistence_interface.md
//
// nlohmann::json 타입을 상위 Model에 노출하지 않기 위한 필드 값/레코드 추상화.

#include <map>
#include <string>
#include <variant>

namespace persistence {

// 하나의 필드 값. nlohmann::json에 대한 캡슐화를 위해 표준 타입만으로 표현한다.
using FieldValue = std::variant<std::monostate, bool, long long, double, std::string>;

// 하나의 레코드(엔티티)를 key-value 필드 집합으로 표현.
using Record = std::map<std::string, FieldValue>;

} // namespace persistence
