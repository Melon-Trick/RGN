#include <rgn/test_lab/terrain.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include <rgn_editor/geometry/scene_object.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/terrain/terrain_brush.h>

#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/test_lab/scenario.h"

namespace rgn_editor {
struct DocumentSourceIdentity {};
Document::Document(InitialScene initial)
    : sourceIdentity_(std::make_shared<const DocumentSourceIdentity>()) {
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
    copy.sourceIdentity_ = sourceIdentity_;
    copy.name = name;
    copy.triangles = triangles;
    copy.actors = actors;
    copy.formation = formation;
    copy.arrivalPlacement = arrivalPlacement;
    copy.avoidanceMotion = avoidanceMotion;
    copy.avoidanceIntents = avoidanceIntents;
    copy.procedural = procedural;
    copy.ground = ground;
    copy.inspection = inspection;
    copy.view = view;
    copy.voxelSize = voxelSize;
    copy.retainedRoutingBudgetBytes = retainedRoutingBudgetBytes;
    copy.maximumTrailPoints = maximumTrailPoints;
    copy.reservedExecution = reservedExecution;
    copy.stationaryCohort = stationaryCohort;
    copy.publicationWorkspaceBytes = publicationWorkspaceBytes;
    copy.trafficEnabled = trafficEnabled;
    copy.groupTraffic = groupTraffic;
    copy.reservationsEnabled = reservationsEnabled;
    copy.reservationAutomaticRecovery = reservationAutomaticRecovery;
    copy.reservationBrakeOnConflict = reservationBrakeOnConflict;
    copy.reservationDelaySteps = reservationDelaySteps;
    copy.reservationDelayStepSeconds = reservationDelayStepSeconds;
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
    rgn::test_lab::Terrain terrain(procedural);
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
        const auto p = rgn::cross(direction, e2);
        const double determinant = rgn::dot(e1, p);
        if (std::abs(determinant) < 1.e-12)
            continue;
        const auto delta = origin - t.a;
        const double u = rgn::dot(delta, p) / determinant;
        if (u < 0 || u > 1)
            continue;
        const auto q = rgn::cross(delta, e1);
        const double v = rgn::dot(direction, q) / determinant;
        if (v < 0 || u + v > 1)
            continue;
        const double distance = rgn::dot(e2, q) / determinant;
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
} // namespace rgn_editor
