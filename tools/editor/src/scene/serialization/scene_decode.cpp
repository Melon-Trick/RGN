#include <rgn/planning/coordination/navigation_congestion.h>
#include <rgn/test_lab/scenario.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <rgn_editor/actors/serialization/actor_codec.h>
#include <rgn_editor/geometry/scene_object.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/reservation_settings.h>
#include <rgn_editor/scene/scene_json.h>
#include <rgn_editor/timing.h>
#include <rgn_editor/view/layer_catalog.h>

#include "../../serialization/arrival_placement_json.h"
#include "../../serialization/avoidance_intents_json.h"
#include "../../serialization/avoidance_motion_json.h"
#include "../../serialization/cohort_policy_json.h"
#include "../../serialization/formation_json.h" // IWYU pragma: keep -- ADL formation program codec.
#include "../../serialization/reservation_cbs_json.h"
#include "../../serialization/reservation_route_catalog_json.h"
#include "../../serialization/scene_vector.h"
#include "../../serialization/settings_json.h" // IWYU pragma: keep -- ADL serializers for native policy values.
#include "../../serialization/size_json.h"
#include "scene_codec.h"
namespace rgn_editor {
using Json = nlohmann::json;
namespace {
void readGeometry(const Json& data, Document& result) {
    std::vector<Triangle> triangles;
    const auto& geometry = data.at("triangles");
    if (geometry.empty() || geometry.size() > 2'000'000)
        throw std::runtime_error("Budget de triangles depasse");
    triangles.reserve(geometry.size());
    for (const auto& t : geometry) {
        if (t.size() != 3)
            throw std::runtime_error("Triangle invalide");
        triangles.push_back({sceneVector(t.at(0)), sceneVector(t.at(1)), sceneVector(t.at(2))});
    }
    std::vector<SceneObject> objects;
    if (data.contains("objects")) {
        if (!data.at("objects").is_array() || data.at("objects").size() > 4096)
            throw std::runtime_error("Budget objets depasse");
        for (const auto& item : data.at("objects")) {
            SceneObject object;
            object.kind = static_cast<ObjectKind>(item.at("kind").get<int>());
            object.name = item.at("name").get<std::string>();
            object.transform = item.at("transform").get<Matrix>();
            object.segments = item.at("segments").get<int>();
            object.enabled = item.at("enabled").get<bool>();
            object.traversal = static_cast<ObjectTraversal>(
                item.value("traversal", object.kind == ObjectKind::ladder ? 2 : 0));
            if (item.contains("traversal_entry"))
                object.traversalEntry = sceneVector(item.at("traversal_entry"));
            if (item.contains("traversal_exit"))
                object.traversalExit = sceneVector(item.at("traversal_exit"));
            objects.push_back(std::move(object));
        }
    }
    result.setScene(std::move(triangles), std::move(objects));
    result.name = data.value("name", result.name);
}
void readRelief(const Json& data, Document& result) {
    if (data.contains("procedural")) {
        const auto& terrain = data.at("procedural");
        result.procedural.terrain.resolution = terrain.at("resolution").get<std::size_t>();
        result.procedural.terrain.amplitude = terrain.at("amplitude").get<float>();
        result.procedural.terrain.cellSize = terrain.at("cell_size").get<float>();
        result.procedural.terrain.baseHeight = terrain.value("base_height", 0.F);
        result.procedural.terrain.frequency = terrain.value("frequency", .055F);
        result.procedural.terrain.octaves = terrain.value("octaves", std::size_t{4});
        result.procedural.terrain.persistence = terrain.value("persistence", .5F);
        result.procedural.seed = terrain.value("seed", std::uint64_t{42});
        if (!result.procedural.terrain.valid())
            throw std::runtime_error("Parametres de relief invalides");
    }
}
void readRuntimeSettings(const Json& data, Document& result) {
    result.voxelSize = data.value("voxel_size", 1.F);
    const auto routingBudget = data.value("retained_routing_budget_bytes", Json(std::size_t{}));
    if (!routingBudget.is_number_unsigned()
        || routingBudget.get<std::uint64_t>() > std::numeric_limits<std::size_t>::max())
        throw std::runtime_error("Budget des champs invalide");
    result.retainedRoutingBudgetBytes = routingBudget.get<std::size_t>();
    result.maximumTrailPoints =
        readJsonSize(data, "maximum_trail_points", result.maximumTrailPoints);
    result.publicationWorkspaceBytes =
        readJsonSize(data, "publication_workspace_bytes", result.publicationWorkspaceBytes);
    if (data.contains("stationary_cohort"))
        readStationaryCohort(data.at("stationary_cohort"), result.stationaryCohort);
    if (data.contains("reserved_execution")) {
        const auto& execution = data.at("reserved_execution");
        result.reservedExecution.enabled =
            execution.value("enabled", result.reservedExecution.enabled);
        result.reservedExecution.maximumWorkspaceBytes = readJsonSize(
            execution, "maximum_workspace_bytes", result.reservedExecution.maximumWorkspaceBytes);
        result.reservedExecution.maximumSeconds =
            execution.value("maximum_seconds", result.reservedExecution.maximumSeconds);
        if (!result.reservedExecution.valid())
            throw std::runtime_error("Duree d'execution reservee invalide");
    }
    if (data.contains("arrival_placement"))
        readArrivalPlacement(data.at("arrival_placement"), result.arrivalPlacement);
    if (data.contains("avoidance_motion"))
        readAvoidanceMotion(data.at("avoidance_motion"), result.avoidanceMotion);
    if (data.contains("avoidance_intents"))
        readAvoidanceIntents(data.at("avoidance_intents"), result.avoidanceIntents);
    if (data.contains("formation"))
        data.at("formation").get_to(result.formation);
}
void readReservations(const Json& data, Document& result) {
    if (data.at("editor_schema").get<unsigned>() < reservationCadenceSceneSchemaVersion)
        result.reservationDelayStepSeconds = static_cast<double>(simulationStepSeconds);
    if (data.contains("reservations")) {
        const auto& reservations = data.at("reservations");
        readReservationCbsJson(reservations, result.reservationRecovery);
        if (reservations.contains("route_catalog"))
            readReservationRouteCatalogJson(reservations.at("route_catalog"),
                                            result.reservationRouteCatalogEnabled,
                                            result.reservationRouteCatalog);
        result.reservationsEnabled = reservations.value("enabled", false);
        result.reservationAutomaticRecovery = reservations.value("automatic_recovery", true);
        result.reservationBrakeOnConflict = reservations.value("brake_on_conflict", true);
        result.reservationRecovery.braking = reservations.value("recovery_braking", false);
        result.reservationRecovery.delayDeparture =
            reservations.value("delay_departure", result.reservationRecovery.delayDeparture);
        result.reservationRecovery.maximumPriorityOrders = reservations.value(
            "maximum_priority_orders", result.reservationRecovery.maximumPriorityOrders);
        result.reservationRecovery.maximumAgents =
            reservations.value("maximum_agents", result.reservationRecovery.maximumAgents);
        result.reservationRecovery.maximumPoints =
            reservations.value("maximum_points", result.reservationRecovery.maximumPoints);
        result.reservationRecovery.trackingMargin =
            reservations.value("tracking_margin", result.reservationRecovery.trackingMargin);
        result.reservationDelayStepSeconds =
            reservations.value("delay_step_seconds", result.reservationDelayStepSeconds);
        result.reservationDelaySteps =
            reservations.value("maximum_delay_steps", result.reservationDelaySteps);
        result.reservationRecovery.maximumSteps =
            reservations.value("maximum_steps", result.reservationRecovery.maximumSteps);
        result.reservationRecovery.goalHoldSeconds =
            reservations.value("goal_hold_seconds", result.reservationRecovery.goalHoldSeconds);
        if (!result.reservationRecovery.valid() || !reservationSettings(result))
            throw std::runtime_error("Configuration de reservations invalide");
    }
}
void readTraffic(const Json& data, Document& result) {
    if (data.contains("traffic")) {
        const auto& traffic = data.at("traffic");
        result.trafficEnabled = traffic.value("enabled", false);
        if (traffic.contains("group_routing"))
            result.groupTraffic = traffic.at("group_routing").get<rgn::NavigationTrafficSettings>();
        if (!result.groupTraffic.valid())
            throw std::runtime_error("Configuration de trafic collectif invalide");
        result.trafficPadding = traffic.value("padding", 1.F);
        result.trafficPressure = traffic.value("pressure", 2.F);
        result.trafficInterval = traffic.value("interval_seconds", .25);
        if (traffic.contains("settings"))
            result.trafficSettings =
                traffic.at("settings").get<rgn::NavigationCongestionSettings>();
        if (!result.trafficSettings.valid()
            || result.trafficSettings.scope != rgn::CongestionScope::world
            || !std::isfinite(result.trafficPadding) || result.trafficPadding < 0
            || !std::isfinite(result.trafficPressure) || result.trafficPressure < 0
            || !std::isfinite(result.trafficInterval) || result.trafficInterval <= 0)
            throw std::runtime_error("Configuration de trafic invalide");
    }
}
void readNavigation(const Json& data, Document& result) {
    result.ground.cellSize = data.value("cell_size", .3F);
    result.ground.cellHeight = data.value("cell_height", .2F);
    result.ground.maximumGeneratedLinks = data.value("maximum_links", std::size_t{});
    if (data.contains("ground"))
        result.ground = data.at("ground").get<rgn::GroundBuildSettings>();
    if (!data.contains("ground") || !data.at("ground").contains("maximumInspectionCells"))
        result.ground.maximumInspectionCells = 100'000;
    if (data.contains("inspection")) {
        const auto& capture = data.at("inspection");
        result.inspection.maximumPrimitives = capture.at("maximum_primitives").get<std::size_t>();
        result.inspection.maximumWorkItems = capture.at("maximum_work_items").get<std::size_t>();
        result.inspection.maximumScratchBytes =
            capture.at("maximum_scratch_bytes").get<std::size_t>();
    }
    if (data.contains("bounds")) {
        result.importedBounds =
            Aabb{sceneVector(data.at("bounds").at(0)), sceneVector(data.at("bounds").at(1))};
        if (!result.importedBounds->valid())
            throw std::runtime_error("Bornes invalides");
    }
    if (!result.ground.valid() || !std::isfinite(result.voxelSize) || result.voxelSize <= 0)
        throw std::runtime_error("Resolution invalide");
}
void readActors(const Json& data, Document& result, bool legacyFlight) {
    result.actors.clear();
    if (data.at("actors").size() > 128)
        throw std::runtime_error("Maximum 128 acteurs");
    for (const auto& a : data.at("actors")) {
        result.actors.push_back(actorFromJson(a, legacyFlight));
    }
}
void readView(const Json& data, Document& result) {
    if (data.contains("layers")) {
        for (std::size_t i = 0; i < layerDefinitions.size(); ++i)
            result.view.visible[i] =
                data.at("layers").value(layerDefinitions[i].name, result.view.visible[i]);
    }
    result.view.selectedActorOnly = data.value("selected_actor_only", true);
    result.view.maximumFlowArrows = std::clamp(data.value("maximum_flow_arrows", 256), 16, 4096);
}
} // namespace
void decodeEditorScene(const Json& data, Document& result) {
    if (data.at("editor_schema") != 1 && data.at("editor_schema") != 2
        && data.at("editor_schema") != actorLocomotionSceneSchemaVersion
        && data.at("editor_schema") != reservationCadenceSceneSchemaVersion
        && data.at("editor_schema") != stationaryRoutingSceneSchemaVersion
        && data.at("editor_schema") != movementPreparationSceneSchemaVersion
        && data.at("editor_schema") != stationaryVisibilitySceneSchemaVersion
        && data.at("editor_schema") != actorPublicationSceneSchemaVersion
        && data.at("editor_schema") != reservedExecutionSceneSchemaVersion
        && data.at("editor_schema") != editorSceneSchemaVersion)
        throw std::runtime_error("Version de scene inconnue");
    readGeometry(data, result);
    readRelief(data, result);
    readRuntimeSettings(data, result);
    readReservations(data, result);
    readTraffic(data, result);
    const bool legacyFlight =
        data.at("editor_schema").get<unsigned>() < actorLocomotionSceneSchemaVersion
        && !data.value("ground_mode", true);
    readNavigation(data, result);
    readActors(data, result, legacyFlight);
    readView(data, result);
}
} // namespace rgn_editor
