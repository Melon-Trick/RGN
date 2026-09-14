#include <beyond_the_stars/test_lab/terrain.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include <bts_editor/document.h>
#include <bts_editor/scene_object.h>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/test_lab/scenario.h"

namespace bts_editor {
ViewOptions::ViewOptions() {
    for (std::size_t i = 0; i < visible.size(); ++i)
        visible[i] = layerDefinitions[i].initial;
}
bool ViewOptions::show(Layer layer) const {
    return visible.at(static_cast<std::size_t>(layer));
}
Document::Document() {
    procedural.terrain.resolution = 33;
    procedural.terrain.amplitude = 1.5F;
    ground.maximumGeneratedLinks = 0;
    actors.push_back({});
    generate();
    undo_.clear();
}
Aabb Document::bounds() const {
    if (importedBounds)
        return *importedBounds;
    auto result = geometryBounds();
    result.min.z -= 2;
    result.max.z += 8;
    return result;
}
Aabb Document::geometryBounds() const {
    if (triangles.empty())
        return {{-16, -16, -2}, {16, 16, 10}};
    auto result = triangles.front().bounds();
    for (const auto& triangle : triangles)
        result = result.merged(triangle.bounds());
    return result;
}
void Document::replaceGeometry(std::vector<Triangle> geometry) {
    setScene(std::move(geometry), {});
}
void Document::generate() {
    beyond_the_stars::test_lab::Terrain terrain(procedural);
    if (!terrain.valid())
        throw std::runtime_error("Parametres de terrain invalides");
    replaceGeometry(terrain.geometry().triangles());
}
void Document::sculpt(Vec3 center, float radius, float amount) {
    if (!center.finite() || !std::isfinite(radius) || radius <= 0 || !std::isfinite(amount))
        throw std::runtime_error("Pinceau invalide");
    auto changed = base_;
    for (auto& triangle : changed) {
        for (auto* point : {&triangle.a, &triangle.b, &triangle.c}) {
            const auto delta = *point - center;
            const float t = std::max(0.F, 1.F - std::hypot(delta.x, delta.y) / radius);
            point->z += amount * t * t * (3.F - 2.F * t);
        }
    }
    setScene(std::move(changed), objects_);
}
void Document::addBox(Vec3 center, Vec3 size) {
    auto object = makeObject(ObjectKind::box, center - Vec3{0, 0, size.z * .5F});
    object.transform[0] = size.x;
    object.transform[5] = size.y;
    object.transform[10] = size.z;
    addObject(std::move(object));
}
std::optional<std::pair<float, std::size_t>> Document::rayHit(Vec3 origin, Vec3 direction) const {
    std::size_t nearestIndex{};
    float nearest = std::numeric_limits<float>::infinity();
    // Double-sided Moller-Trumbore picking; navigation never consumes this hit test.
    for (std::size_t index = 0; index < triangles.size(); ++index) {
        const auto& t = triangles[index];
        const auto e1 = t.b - t.a, e2 = t.c - t.a;
        const auto p = beyond_the_stars::cross(direction, e2);
        const double determinant = beyond_the_stars::dot(e1, p);
        if (std::abs(determinant) < 1.e-12)
            continue;
        const auto delta = origin - t.a;
        const double u = beyond_the_stars::dot(delta, p) / determinant;
        if (u < 0 || u > 1)
            continue;
        const auto q = beyond_the_stars::cross(delta, e1);
        const double v = beyond_the_stars::dot(direction, q) / determinant;
        if (v < 0 || u + v > 1)
            continue;
        const double distance = beyond_the_stars::dot(e2, q) / determinant;
        if (distance >= 0 && distance < nearest) {
            nearest = static_cast<float>(distance);
            nearestIndex = index;
        }
    }
    if (!std::isfinite(nearest))
        return std::nullopt;
    return std::pair{nearest, nearestIndex};
}
std::optional<Vec3> Document::pick(Vec3 origin, Vec3 direction) const {
    const auto hit = rayHit(origin, direction);
    if (!hit)
        return std::nullopt;
    return origin + direction * hit->first;
}
int Document::pickObject(Vec3 origin, Vec3 direction) const {
    const auto hit = rayHit(origin, direction);
    return hit ? owners_.at(hit->second) : -1;
}
} // namespace bts_editor
