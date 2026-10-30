#pragma once
#include <rgn/navigation/foundation/navigation_types.h>

#include <stdexcept>

#include <nlohmann/json.hpp>

#include "value_json.h"

namespace rgn_editor {
using Json = nlohmann::json;
using rgn::Vec3;
inline Json sceneVector(Vec3 value) {
    return jsonValue(value);
}
inline Vec3 sceneVector(const Json& value) {
    if (!value.is_array() || value.size() != 3)
        throw std::runtime_error("Vecteur invalide");
    Vec3 result{value.at(0).get<float>(), value.at(1).get<float>(), value.at(2).get<float>()};
    if (!result.finite())
        throw std::runtime_error("Vecteur non fini");
    return result;
}
} // namespace rgn_editor
