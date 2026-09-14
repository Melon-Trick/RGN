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
    if (triangles.empty())
        return {{-16, -16, -2}, {16, 16, 10}};
    auto result = triangles.front().bounds();
    for (const auto& triangle : triangles)
        result = result.merged(triangle.bounds());
    result.min.z -= 2;
    result.max.z += 8;
    return result;
}
void Document::replaceGeometry(std::vector<Triangle> geometry) {
    if (geometry.empty() || geometry.size() > 2'000'000)
        throw std::runtime_error("Terrain vide ou budget de triangles depasse");
    for (const auto& t : geometry)
        if (!t.a.finite() || !t.b.finite() || !t.c.finite())
            throw std::runtime_error("Coordonnees non finies");
    // The undo budget is proportional to geometry, not an unbounded edit history.
    std::size_t points = geometry.size();
    for (const auto& entry : undo_)
        points += entry.triangles.size();
    while (!undo_.empty() && (undo_.size() >= 8 || points + triangles.size() > 2'000'000)) {
        points -= undo_.front().triangles.size();
        undo_.erase(undo_.begin());
    }
    if (triangles.size() + geometry.size() <= 2'000'000)
        undo_.push_back({std::move(triangles), importedBounds});
    triangles = std::move(geometry);
    importedBounds.reset();
    ++revision;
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
    auto changed = triangles;
    for (auto& triangle : changed) {
        for (auto* point : {&triangle.a, &triangle.b, &triangle.c}) {
            const auto delta = *point - center;
            const float t = std::max(0.F, 1.F - std::hypot(delta.x, delta.y) / radius);
            point->z += amount * t * t * (3.F - 2.F * t);
        }
    }
    replaceGeometry(std::move(changed));
}
bool Document::undo() {
    if (undo_.empty())
        return false;
    triangles = std::move(undo_.back().triangles);
    importedBounds = undo_.back().bounds;
    undo_.pop_back();
    ++revision;
    return true;
}
void Document::addBox(Vec3 center, Vec3 size) {
    beyond_the_stars::test_lab::StaticBoxSettings box;
    box.center = center;
    box.halfExtents = size * .5F;
    if (!box.valid())
        throw std::runtime_error("Dimensions de bloc invalides");
    auto changed = triangles;
    beyond_the_stars::test_lab::appendBoxGeometry(changed, box);
    replaceGeometry(std::move(changed));
}
std::optional<Vec3> Document::pick(Vec3 origin, Vec3 direction) const {
    float nearest = std::numeric_limits<float>::infinity();
    // Double-sided Moller-Trumbore picking; navigation never consumes this hit test.
    for (const auto& t : triangles) {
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
        if (distance >= 0 && distance < nearest)
            nearest = static_cast<float>(distance);
    }
    if (!std::isfinite(nearest))
        return std::nullopt;
    return origin + direction * nearest;
}
} // namespace bts_editor
