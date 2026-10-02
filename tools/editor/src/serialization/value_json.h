#pragma once
#include <rgn/navigation/foundation/navigation_types.h>

#include <stdexcept>

#include <nlohmann/json.hpp>
namespace rgn_editor {
inline nlohmann::json jsonValue(rgn::Vec3 v) {
    return {v.x, v.y, v.z};
}
template <class T>
nlohmann::json jsonValue(const T& v) {
    return v;
}
inline void readJsonValue(const nlohmann::json& j, rgn::Vec3& v) {
    if (!j.is_array() || j.size() != 3)
        throw std::invalid_argument("Un vecteur attend trois composantes");
    v = {j.at(0).get<float>(), j.at(1).get<float>(), j.at(2).get<float>()};
}
template <class T>
void readJsonValue(const nlohmann::json& j, T& v) {
    j.get_to(v);
}
} // namespace rgn_editor
