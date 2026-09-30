#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include <bts_editor/geometry/scene_object.h>

#include "primitives/generator.h"

namespace bts_editor {
using namespace beyond_the_stars;
Vec3 transformPoint(const Matrix& m, Vec3 p) {
    return {m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12],
            m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13],
            m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14]};
}
bool SceneObject::valid() const {
    if (traversal < ObjectTraversal::none || traversal > ObjectTraversal::ladder
        || !traversalEntry.finite() || !traversalExit.finite())
        return false;
    if (kind == ObjectKind::column && segments < 3)
        return false;
    if (kind < ObjectKind::box || kind >= ObjectKind::count || segments < 2 || segments > 64
        || !std::all_of(
            transform.begin(), transform.end(), [](float v) { return std::isfinite(v); }))
        return false;
    const auto& m = transform;
    const Vec3 x{m[0], m[1], m[2]}, y{m[4], m[5], m[6]}, z{m[8], m[9], m[10]};
    return m[3] == 0 && m[7] == 0 && m[11] == 0 && m[15] == 1 && dot(x, cross(y, z)) > 1.e-9F
           && x.length() < 100000 && y.length() < 100000 && z.length() < 100000;
}
SceneObject makeObject(ObjectKind kind, Vec3 position) {
    if (kind < ObjectKind::box || kind >= ObjectKind::count)
        throw std::runtime_error("Type d'objet inconnu");
    const auto& preset = objectPresets.at(static_cast<std::size_t>(kind));
    SceneObject object;
    object.kind = kind;
    if (kind == ObjectKind::ladder)
        object.traversal = ObjectTraversal::ladder;
    object.name = preset.name;
    object.transform[0] = preset.size.x;
    object.transform[5] = preset.size.y;
    object.transform[10] = preset.size.z;
    object.transform[12] = position.x;
    object.transform[13] = position.y;
    object.transform[14] = position.z;
    return object;
}
std::vector<Triangle> objectGeometry(const SceneObject& object) {
    if (!object.valid())
        throw std::runtime_error("Transformation ou parametres invalides");
    if (!object.enabled)
        return {};
    const auto selected = scene_geometry::generator(object.kind);
    if (!selected)
        throw std::runtime_error("Geometrie non enregistree");
    auto result = selected(object.segments);
    for (auto& triangle : result) {
        triangle.a = transformPoint(object.transform, triangle.a);
        triangle.b = transformPoint(object.transform, triangle.b);
        triangle.c = transformPoint(object.transform, triangle.c);
    }
    return result;
}
} // namespace bts_editor
