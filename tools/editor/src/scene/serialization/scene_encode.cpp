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
#include "../../serialization/keys/scene_keys.h"
#include "../../serialization/reservation_cbs_json.h"
#include "../../serialization/reservation_route_catalog_json.h"
#include "../../serialization/scene_vector.h"
#include "../../serialization/settings_json.h" // IWYU pragma: keep -- ADL serializers for native policy values.

namespace rgn_editor {
namespace scene_fields = rgn_editor::serialization_keys::scene;
} // namespace rgn_editor

namespace rgn_editor {
using Json = nlohmann::json;
Json documentJson(const Document& document) {
    Json data = {{scene_fields::editor_schema, editorSceneSchemaVersion},
                 {scene_fields::name, document.name},
                 {scene_fields::voxel_size, document.voxelSize},
                 {scene_fields::cell_size, document.ground.cellSize},
                 {scene_fields::cell_height, document.ground.cellHeight},
                 {scene_fields::maximum_links, document.ground.maximumGeneratedLinks}};
    data[scene_fields::ground] = document.ground;
    data[scene_fields::formation] = document.formation;
    data[scene_fields::avoidance_motion] = avoidanceMotionJson(document.avoidanceMotion);
    data[scene_fields::arrival_placement] = arrivalPlacementJson(document.arrivalPlacement);
    data[scene_fields::avoidance_intents] = avoidanceIntentsJson(document.avoidanceIntents);
    data[scene_fields::traffic] = {{scene_fields::enabled, document.trafficEnabled},
                                   {scene_fields::group_routing, document.groupTraffic},
                                   {scene_fields::padding, document.trafficPadding},
                                   {scene_fields::pressure, document.trafficPressure},
                                   {scene_fields::interval_seconds, document.trafficInterval},
                                   {scene_fields::settings, document.trafficSettings}};
    data[scene_fields::reservations] = {
        {scene_fields::enabled, document.reservationsEnabled},
        {scene_fields::tracking_margin, document.reservationRecovery.trackingMargin},
        {scene_fields::delay_departure, document.reservationRecovery.delayDeparture},
        {scene_fields::maximum_priority_orders, document.reservationRecovery.maximumPriorityOrders},
        {scene_fields::automatic_recovery, document.reservationAutomaticRecovery},
        {scene_fields::brake_on_conflict, document.reservationBrakeOnConflict},
        {scene_fields::recovery_braking, document.reservationRecovery.braking},
        {scene_fields::maximum_agents, document.reservationRecovery.maximumAgents},
        {scene_fields::maximum_points, document.reservationRecovery.maximumPoints},
        {scene_fields::maximum_delay_steps, document.reservationDelaySteps},
        {scene_fields::delay_step_seconds, document.reservationDelayStepSeconds},
        {scene_fields::maximum_steps, document.reservationRecovery.maximumSteps},
        {scene_fields::goal_hold_seconds, document.reservationRecovery.goalHoldSeconds}};
    data[scene_fields::reservations].update(reservationCbsJson(document.reservationRecovery));
    data[scene_fields::reservations][scene_fields::route_catalog] = reservationRouteCatalogJson(
        document.reservationRouteCatalogEnabled, document.reservationRouteCatalog);
    data[scene_fields::inspection] = {
        {scene_fields::maximum_primitives, document.inspection.maximumPrimitives},
        {scene_fields::maximum_work_items, document.inspection.maximumWorkItems},
        {scene_fields::maximum_scratch_bytes, document.inspection.maximumScratchBytes}};
    data[scene_fields::retained_routing_budget_bytes] = document.retainedRoutingBudgetBytes;
    data[scene_fields::maximum_trail_points] = document.maximumTrailPoints;
    data[scene_fields::publication_workspace_bytes] = document.publicationWorkspaceBytes;
    data[scene_fields::stationary_cohort] = stationaryCohortJson(document.stationaryCohort);
    data[scene_fields::reserved_execution] = {
        {scene_fields::enabled, document.reservedExecution.enabled},
        {scene_fields::maximum_workspace_bytes, document.reservedExecution.maximumWorkspaceBytes},
        {scene_fields::maximum_seconds, document.reservedExecution.maximumSeconds}};
    data[scene_fields::procedural] = {
        {scene_fields::resolution, document.procedural.terrain.resolution},
        {scene_fields::amplitude, document.procedural.terrain.amplitude},
        {scene_fields::cell_size, document.procedural.terrain.cellSize},
        {scene_fields::base_height, document.procedural.terrain.baseHeight},
        {scene_fields::frequency, document.procedural.terrain.frequency},
        {scene_fields::octaves, document.procedural.terrain.octaves},
        {scene_fields::persistence, document.procedural.terrain.persistence},
        {scene_fields::seed, document.procedural.seed}};
    if (document.importedBounds)
        data[scene_fields::bounds] = {sceneVector(document.importedBounds->min),
                                      sceneVector(document.importedBounds->max)};
    data[scene_fields::triangles] = Json::array();
    for (const auto& t : document.baseGeometry())
        data[scene_fields::triangles].push_back(
            {sceneVector(t.a), sceneVector(t.b), sceneVector(t.c)});
    data[scene_fields::objects] = Json::array();
    for (const auto& object : document.objects())
        data[scene_fields::objects].push_back(
            {{scene_fields::kind, static_cast<int>(object.kind)},
             {scene_fields::name, object.name},
             {scene_fields::transform, object.transform},
             {scene_fields::segments, object.segments},
             {scene_fields::enabled, object.enabled},
             {scene_fields::traversal, static_cast<int>(object.traversal)},
             {scene_fields::traversal_entry, sceneVector(object.traversalEntry)},
             {scene_fields::traversal_exit, sceneVector(object.traversalExit)}});
    data[scene_fields::actors] = actorDefinitionsJson(document.actors);
    for (std::size_t i = 0; i < layerDefinitions.size(); ++i)
        data[scene_fields::layers][layerDefinitions[i].name] = document.view.visible[i];
    data[scene_fields::selected_actor_only] = document.view.selectedActorOnly;
    data[scene_fields::maximum_flow_arrows] = document.view.maximumFlowArrows;
    return data;
}
} // namespace rgn_editor
