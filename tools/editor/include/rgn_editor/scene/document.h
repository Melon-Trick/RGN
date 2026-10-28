#pragma once
#include <rgn/engine/routing/navigation_reservation_route_catalog.h>
#include <rgn/motion/avoidance/avoidance_motion.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/control/navigation_traffic_arbitration.h>
#include <rgn/navigation/configuration/navigation_defaults.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/coordination/navigation_congestion.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <rgn_editor/actors/definition.h>
#include <rgn_editor/avoidance_intents.h>
#include <rgn_editor/coordination/arrival/placement.h>
#include <rgn_editor/coordination/cohorts/cohort_policy.h>
#include <rgn_editor/coordination/reservations/actor_continuation.h>
#include <rgn_editor/formation_program.h>
#include <rgn_editor/geometry/scene_object.h>
#include <rgn_editor/scene/terrain/terrain_brush.h>
#include <rgn_editor/view/view_options.h>

namespace rgn_editor {
using rgn::Aabb;
using rgn::Triangle;
using rgn::Vec3;

enum class InitialScene {
    example,
    empty
};
struct DocumentSourceIdentity;
struct Document {
    ActorContinuationPolicy reservedExecution;
    StationaryCohortPolicy stationaryCohort;
    FormationProgram formation;
    ArrivalPlacementPolicy arrivalPlacement;
    rgn::AvoidanceMotionSettings avoidanceMotion;
    AvoidanceIntentPolicy avoidanceIntents;
    bool reservationRouteCatalogEnabled{};
    rgn::NavigationReservationRouteCatalogSettings reservationRouteCatalog;
    bool reservationsEnabled{};
    bool reservationAutomaticRecovery{true};
    bool reservationBrakeOnConflict{true};
    std::size_t reservationDelaySteps{100};
    double reservationDelayStepSeconds{
        rgn::configuration::defaults::pathfinding::reservations::delayStepSeconds};
    rgn::NavigationReservationRecoverySettings reservationRecovery;
    bool trafficEnabled{};
    rgn::NavigationTrafficSettings groupTraffic;
    float trafficPadding{1}, trafficPressure{2};
    double trafficInterval{.25};
    rgn::NavigationCongestionSettings trafficSettings =
        rgn::NavigationCongestionSettings{}.appliesTo(rgn::CongestionScope::world);
    std::string name{"Terrain"};
    std::vector<Triangle> triangles;
    std::vector<ActorDefinition> actors;
    rgn::test_lab::Scenario procedural;
    rgn::GroundBuildSettings ground;
    rgn::InspectionSettings inspection;
    ViewOptions view;
    float voxelSize{1};
    std::size_t retainedRoutingBudgetBytes{};
    std::size_t maximumTrailPoints{
        rgn::configuration::defaults::runtime::studioRecording::maximumTrailPoints};
    std::size_t publicationWorkspaceBytes{
        rgn::configuration::defaults::runtime::studioPublication::maximumWorkspaceBytes};
    std::optional<Aabb> importedBounds;
    std::uint64_t revision{};

    explicit Document(InitialScene initial = InitialScene::example);
    /// In-process identity paired with revision, shared by copies/snapshots and
    /// distinct for independently created/loaded documents. The pin prevents
    /// address reuse while a runner/report/continuation still refers to it.
    /// This is not a content hash: public navigation/configuration edits must
    /// advance revision through the editing/application contract. Not serialized.
    [[nodiscard]] const std::shared_ptr<const DocumentSourceIdentity>&
    sourceIdentity() const noexcept {
        return sourceIdentity_;
    }
    [[nodiscard]] Document snapshot() const;
    [[nodiscard]] Aabb bounds() const;
    [[nodiscard]] Aabb geometryBounds() const;
    [[nodiscard]] int triangleOwner(std::size_t index) const {
        return owners_.at(index);
    }
    void generate();
    void paint(Vec3 center, const TerrainBrush& brush, bool checkpoint = true);
    void sculpt(Vec3 center,
                float radius,
                float amount,
                bool checkpoint = true,
                std::optional<float> targetHeight = {});
    void addBox(Vec3 center, Vec3 size);
    bool undo();
    bool redo();
    [[nodiscard]] const std::vector<SceneObject>& objects() const {
        return objects_;
    }
    [[nodiscard]] const std::vector<Triangle>& baseGeometry() const {
        return base_;
    }
    void
    setScene(std::vector<Triangle> base, std::vector<SceneObject> objects, bool checkpoint = true);
    void addObject(SceneObject object);
    void updateObject(std::size_t index, SceneObject object, bool checkpoint = true);
    void removeObject(std::size_t index);
    [[nodiscard]] int pickObject(Vec3 origin, Vec3 direction) const;
    void replaceGeometry(std::vector<Triangle> geometry);
    [[nodiscard]] std::optional<Vec3> pick(Vec3 origin, Vec3 direction) const;

private:
    std::shared_ptr<const DocumentSourceIdentity> sourceIdentity_;
    struct GeometryState {
        std::vector<Triangle> triangles;
        std::vector<SceneObject> objects;
        std::optional<Aabb> bounds;
    };
    std::vector<GeometryState> undo_;
    std::vector<GeometryState> redo_;
    std::vector<Triangle> base_;
    std::vector<SceneObject> objects_;
    std::vector<int> owners_;
    [[nodiscard]] std::optional<std::pair<float, std::size_t>> rayHit(Vec3 origin,
                                                                      Vec3 direction) const;
    bool restore(std::vector<GeometryState>& from, std::vector<GeometryState>& to);
};

} // namespace rgn_editor
