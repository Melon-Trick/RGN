#include <cmath>
#include <cstddef>
#include <optional>

#include <bts_editor/scene/document.h>
#include <bts_editor/scene/editing/scene_edit.h>

namespace bts_editor {
std::optional<Vec3> planeHit(Vec3 origin, Vec3 direction, float height) {
    if (!origin.finite() || !direction.finite() || !std::isfinite(height)
        || std::abs(direction.z) <= 1.e-6F)
        return std::nullopt;
    const float distance = (height - origin.z) / direction.z;
    return distance >= 0 ? std::optional<Vec3>(origin + direction * distance) : std::nullopt;
}
bool SceneDrag::begin(
    EditTarget kind, std::size_t selected, Vec3 position, Vec3 origin, Vec3 direction) {
    target = EditTarget::none;
    const auto hit = planeHit(origin, direction, position.z);
    if (!hit || kind == EditTarget::none)
        return false;
    target = kind;
    index = selected;
    anchor = position;
    grab = *hit;
    recorded = false;
    return true;
}
bool SceneDrag::update(Document& document, Vec3 origin, Vec3 direction, float snap) {
    const auto hit = planeHit(origin, direction, anchor.z);
    if (!hit || target == EditTarget::none)
        return false;
    auto delta = *hit - grab;
    if (snap > 0 && std::isfinite(snap)) {
        delta.x = std::round(delta.x / snap) * snap;
        delta.y = std::round(delta.y / snap) * snap;
    }
    const auto position = anchor + delta;
    if (target == EditTarget::object && index < document.objects().size()) {
        auto object = document.objects()[index];
        if (Vec3{object.transform[12], object.transform[13], object.transform[14]} == position)
            return false;
        object.transform[12] = position.x;
        object.transform[13] = position.y;
        object.transform[14] = position.z;
        document.updateObject(index, object, !recorded);
    } else if (target == EditTarget::agent && index < document.actors.size()) {
        if (document.actors[index].start == position)
            return false;
        document.actors[index].start = position;
    } else
        return false;
    recorded = true;
    return true;
}
} // namespace bts_editor
