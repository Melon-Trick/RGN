#include <rgn/test_lab/scenario.h>

#include <cstddef>

#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <rgn_editor/actors/serialization/actor_codec.h>
#include <rgn_editor/geometry/scene_object.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_json.h>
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

namespace rgn_editor {
using Json = nlohmann::json;
Json documentJson(const Document& document) {
    Json data = {{"editor_schema", editorSceneSchemaVersion},
                 {"name", document.name},
                 {"voxel_size", document.voxelSize},
                 {"cell_size", document.ground.cellSize},
                 {"cell_height", document.ground.cellHeight},
                 {"maximum_links", document.ground.maximumGeneratedLinks}};
    data["ground"] = document.ground;
    data["formation"] = document.formation;
    data["avoidance_motion"] = avoidanceMotionJson(document.avoidanceMotion);
    data["arrival_placement"] = arrivalPlacementJson(document.arrivalPlacement);
    data["avoidance_intents"] = avoidanceIntentsJson(document.avoidanceIntents);
    data["traffic"] = {{"enabled", document.trafficEnabled},
                       {"group_routing", document.groupTraffic},
                       {"padding", document.trafficPadding},
                       {"pressure", document.trafficPressure},
                       {"interval_seconds", document.trafficInterval},
                       {"settings", document.trafficSettings}};
    data["reservations"] = {
        {"enabled", document.reservationsEnabled},
        {"tracking_margin", document.reservationRecovery.trackingMargin},
        {"delay_departure", document.reservationRecovery.delayDeparture},
        {"maximum_priority_orders", document.reservationRecovery.maximumPriorityOrders},
        {"automatic_recovery", document.reservationAutomaticRecovery},
        {"brake_on_conflict", document.reservationBrakeOnConflict},
        {"recovery_braking", document.reservationRecovery.braking},
        {"maximum_agents", document.reservationRecovery.maximumAgents},
        {"maximum_points", document.reservationRecovery.maximumPoints},
        {"maximum_delay_steps", document.reservationDelaySteps},
        {"delay_step_seconds", document.reservationDelayStepSeconds},
        {"maximum_steps", document.reservationRecovery.maximumSteps},
        {"goal_hold_seconds", document.reservationRecovery.goalHoldSeconds}};
    data["reservations"].update(reservationCbsJson(document.reservationRecovery));
    data["reservations"]["route_catalog"] = reservationRouteCatalogJson(
        document.reservationRouteCatalogEnabled, document.reservationRouteCatalog);
    data["inspection"] = {{"maximum_primitives", document.inspection.maximumPrimitives},
                          {"maximum_work_items", document.inspection.maximumWorkItems},
                          {"maximum_scratch_bytes", document.inspection.maximumScratchBytes}};
    data["retained_routing_budget_bytes"] = document.retainedRoutingBudgetBytes;
    data["maximum_trail_points"] = document.maximumTrailPoints;
    data["publication_workspace_bytes"] = document.publicationWorkspaceBytes;
    data["stationary_cohort"] = stationaryCohortJson(document.stationaryCohort);
    data["reserved_execution"] = {
        {"enabled", document.reservedExecution.enabled},
        {"maximum_workspace_bytes", document.reservedExecution.maximumWorkspaceBytes},
        {"maximum_seconds", document.reservedExecution.maximumSeconds}};
    data["procedural"] = {{"resolution", document.procedural.terrain.resolution},
                          {"amplitude", document.procedural.terrain.amplitude},
                          {"cell_size", document.procedural.terrain.cellSize},
                          {"base_height", document.procedural.terrain.baseHeight},
                          {"frequency", document.procedural.terrain.frequency},
                          {"octaves", document.procedural.terrain.octaves},
                          {"persistence", document.procedural.terrain.persistence},
                          {"seed", document.procedural.seed}};
    if (document.importedBounds)
        data["bounds"] = {sceneVector(document.importedBounds->min),
                          sceneVector(document.importedBounds->max)};
    data["triangles"] = Json::array();
    for (const auto& t : document.baseGeometry())
        data["triangles"].push_back({sceneVector(t.a), sceneVector(t.b), sceneVector(t.c)});
    data["objects"] = Json::array();
    for (const auto& object : document.objects())
        data["objects"].push_back({{"kind", static_cast<int>(object.kind)},
                                   {"name", object.name},
                                   {"transform", object.transform},
                                   {"segments", object.segments},
                                   {"enabled", object.enabled},
                                   {"traversal", static_cast<int>(object.traversal)},
                                   {"traversal_entry", sceneVector(object.traversalEntry)},
                                   {"traversal_exit", sceneVector(object.traversalExit)}});
    data["actors"] = actorDefinitionsJson(document.actors);
    for (std::size_t i = 0; i < layerDefinitions.size(); ++i)
        data["layers"][layerDefinitions[i].name] = document.view.visible[i];
    data["selected_actor_only"] = document.view.selectedActorOnly;
    data["maximum_flow_arrows"] = document.view.maximumFlowArrows;
    return data;
}
} // namespace rgn_editor
