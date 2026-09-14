#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/test_lab/scenario.h>
#include <beyond_the_stars/test_lab/terrain.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include <bts_editor/scene_object.h>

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
    std::vector<Triangle> result;
    if (!object.enabled)
        return result;
    const auto box = [&](Vec3 min, Vec3 max) {
        test_lab::StaticBoxSettings settings;
        settings.center = (min + max) * .5F;
        settings.halfExtents = (max - min) * .5F;
        test_lab::appendBoxGeometry(result, settings);
    };
    switch (object.kind) {
        case ObjectKind::ramp: {
            const Vec3 a{-.5F, -.5F, 0}, b{.5F, -.5F, 0}, c{.5F, .5F, 0}, d{-.5F, .5F, 0},
                e{-.5F, .5F, 1}, f{.5F, .5F, 1};
            result = {{a, b, f},
                      {a, f, e},
                      {a, d, c},
                      {a, c, b},
                      {d, e, f},
                      {d, f, c},
                      {a, e, d},
                      {b, c, f}};
            break;
        }
        case ObjectKind::stairs:
            for (int i = 0; i < object.segments; ++i) {
                const float low = static_cast<float>(i) / static_cast<float>(object.segments);
                const float high = static_cast<float>(i + 1) / static_cast<float>(object.segments);
                box({-.5F, low - .5F, 0}, {.5F, high - .5F, high});
            }
            break;
        case ObjectKind::ladder:
            box({-.5F, -.25F, 0}, {-.4F, .25F, 1});
            box({.4F, -.25F, 0}, {.5F, .25F, 1});
            for (int i = 0; i < object.segments; ++i) {
                const float z = static_cast<float>(i + 1) / static_cast<float>(object.segments + 1);
                box({-.4F, -.5F, z - .015F}, {.4F, .5F, z + .015F});
            }
            break;
        case ObjectKind::column:
            for (int i = 0; i < object.segments; ++i) {
                const float a =
                    math::tau * static_cast<float>(i) / static_cast<float>(object.segments);
                const float b =
                    math::tau * static_cast<float>(i + 1) / static_cast<float>(object.segments);
                const Vec3 p{.5F * std::cos(a), .5F * std::sin(a), 0},
                    q{.5F * std::cos(b), .5F * std::sin(b), 0}, up{0, 0, 1};
                result.push_back({p, q, q + up});
                result.push_back({p, q + up, p + up});
                result.push_back({{}, q, p});
                result.push_back({up, p + up, q + up});
            }
            break;
        case ObjectKind::bridge:
            box({-.5F, -.5F, .85F}, {.5F, .5F, 1});
            box({-.5F, -.5F, 0}, {.5F, -.4F, .85F});
            box({-.5F, .4F, 0}, {.5F, .5F, .85F});
            break;
        default:
            box({-.5F, -.5F, 0}, {.5F, .5F, 1});
            break;
    }
    for (auto& triangle : result) {
        triangle.a = transformPoint(object.transform, triangle.a);
        triangle.b = transformPoint(object.transform, triangle.b);
        triangle.c = transformPoint(object.transform, triangle.c);
    }
    return result;
}
} // namespace bts_editor
