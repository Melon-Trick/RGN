#include <beyond_the_stars/test_lab/terrain.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include <bts_editor/document.h>
#include <bts_editor/scene_object.h>
#include <bts_editor/terrain_brush.h>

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
void ViewOptions::applyPreset(ViewPreset preset) {
    visible.fill(false);
    for (const auto layer : {Layer::terrain, Layer::actors})
        visible[static_cast<std::size_t>(layer)] = true;
    if (preset == ViewPreset::navigation) {
        visible[static_cast<std::size_t>(Layer::curve)] = true;
        visible[static_cast<std::size_t>(Layer::corridor)] = true;
    } else
        visible[static_cast<std::size_t>(preset == ViewPreset::regions ? Layer::regions
                                                                       : Layer::navmesh)] = true;
    xray = false;
    regionFilter = -1;
}
Document::Document(InitialScene initial) {
    procedural.terrain.resolution = 33;
    procedural.terrain.amplitude = initial == InitialScene::empty ? 0.F : 1.5F;
    ground.maximumGeneratedLinks = 0;
    ground.maximumInspectionCells = 100'000;
    if (initial == InitialScene::example)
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
Document Document::snapshot() const {
    Document copy(InitialScene::empty);
    copy.name = name;
    copy.triangles = triangles;
    copy.actors = actors;
    copy.formation = formation;
    copy.avoidanceMotion = avoidanceMotion;
    copy.avoidanceIntents = avoidanceIntents;
    copy.procedural = procedural;
    copy.ground = ground;
    copy.inspection = inspection;
    copy.view = view;
    copy.voxelSize = voxelSize;
    copy.retainedRoutingBudgetBytes = retainedRoutingBudgetBytes;
    copy.trafficEnabled = trafficEnabled;
    copy.groupTraffic = groupTraffic;
    copy.reservationsEnabled = reservationsEnabled;
    copy.reservationAutomaticRecovery = reservationAutomaticRecovery;
    copy.reservationBrakeOnConflict = reservationBrakeOnConflict;
    copy.reservationDelaySteps = reservationDelaySteps;
    copy.reservationRecovery = reservationRecovery;
    copy.reservationRouteCatalogEnabled = reservationRouteCatalogEnabled;
    copy.reservationRouteCatalog = reservationRouteCatalog;
    copy.trafficPadding = trafficPadding;
    copy.trafficPressure = trafficPressure;
    copy.trafficInterval = trafficInterval;
    copy.trafficSettings = trafficSettings;
    copy.importedBounds = importedBounds;
    copy.revision = revision;
    copy.base_ = base_;
    copy.objects_ = objects_;
    copy.owners_ = owners_;
    return copy;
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
void Document::sculpt(
    Vec3 center, float radius, float amount, bool checkpoint, std::optional<float> targetHeight) {
    paint(center,
          {radius,
           amount,
           targetHeight.value_or(0),
           targetHeight ? BrushOperation::flatten : BrushOperation::elevate},
          checkpoint);
}
void Document::paint(Vec3 center, const TerrainBrush& brush, bool checkpoint) {
    auto changed = base_;
    applyTerrainBrush(changed, center, brush);
    setScene(std::move(changed), objects_, checkpoint);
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
