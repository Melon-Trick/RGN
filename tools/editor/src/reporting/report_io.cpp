#include <rgn/navigation/foundation/navigation_inspection.h>
#include <rgn/planning/core/navigation_corridor.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <limits>
#include <stdexcept>
#include <utility>

#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <rgn_editor/actors/runtime/motion_publication.h>
#include <rgn_editor/body_audit.h>
#include <rgn_editor/coordination/arrival/rested_retarget.h>
#include <rgn_editor/coordination/cohorts/braking_cohort.h>
#include <rgn_editor/coordination/cohorts/cohort_publication.h>
#include <rgn_editor/coordination/reservations/actor_continuation.h>
#include <rgn_editor/framework/io/json_file.h>
#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/reservation_settings.h>
#include <rgn_editor/scene/scene_json.h>

#include "../serialization/arrival_placement_json.h"
#include "../serialization/avoidance_intents_json.h"
#include "../serialization/dynamics_json.h"
#include "../serialization/formation_json.h" // IWYU pragma: keep -- ADL formation program codec.
#include "../serialization/reservation_cbs_json.h"
#include "../serialization/reservation_route_catalog_json.h"
#include "../serialization/settings_json.h" // IWYU pragma: keep -- ADL query policy codec.

namespace rgn_editor {
namespace {
// Value transport only: no owner mutation, sampling, allocation admission or
// motion selection. Absence of a ledger remains JSON null, never zero usage.
nlohmann::json actorFramePublicationJson(const ActorPublicationWorkspaceInfo& publication,
                                         const Document& document) {
    return {{"workspace_present", publication.present},
            {"ledger_enabled", publication.ledgerEnabled},
            {"staging_bytes", publication.stagingBytes},
            {"admitted_bytes",
             publication.ledgerEnabled ? nlohmann::json(publication.usedBytes)
                                       : nlohmann::json(nullptr)},
            {"maximum_workspace_bytes", document.publicationWorkspaceBytes},
            {"committed_frames", publication.committedFrames},
            {"maximum_trail_points", document.maximumTrailPoints}};
}
nlohmann::json reservedExecutionJson(const ActorContinuationAudit& audit,
                                     const ActorContinuationPolicy& policy) {
    const auto& execution = audit.execution;
    return {{"enabled", policy.enabled},
            {"retained", audit.retained},
            {"status",
             policy.enabled ? nlohmann::json(static_cast<unsigned>(execution.status))
                            : nlohmann::json(nullptr)},
            {"active", execution.active},
            {"members", execution.members},
            {"controlled", execution.controlled},
            {"authorized_frames", execution.steps},
            {"applied_frames", audit.appliedFrames},
            {"next_seconds", execution.nextSeconds},
            {"ledger_enabled", audit.ledgerEnabled},
            {"admitted_bytes",
             audit.ledgerEnabled ? nlohmann::json(audit.admittedBytes) : nlohmann::json(nullptr)},
            {"maximum_workspace_bytes", policy.maximumWorkspaceBytes},
            {"maximum_seconds", policy.maximumSeconds},
            {"failure_identity", execution.identity},
            {"reservation_status", static_cast<unsigned>(execution.reservation.status)},
            {"supports_hot_rebuild", false},
            {"host_contract", "exact_kinematic_reserved_once_idle"}};
}
nlohmann::json cohortPreparationJson(const StationaryActorCohortInfo& cohort) {
    const auto& grant = *cohort.requestedGrant;
    const auto& prepared = cohort.preparation;
    nlohmann::json result{{"status", static_cast<unsigned>(cohort.status)},
                          {"published", cohort.published},
                          {"capture_status", static_cast<unsigned>(cohort.execution)},
                          {"reservation_status", static_cast<unsigned>(cohort.reservation.status)},
                          {"moving_members", prepared.members},
                          {"orders", prepared.orders},
                          {"physical_steps", prepared.physicalSteps},
                          {"certificate_checks", prepared.certificateChecks},
                          {"host_mirror_bytes", cohort.hostMirrorBytes},
                          {"deadline_enabled", cohort.deadlineEnabled},
                          {"requested_grant",
                           {{"maximum_bodies", grant.maximumBodies},
                            {"maximum_orders", grant.maximumOrders},
                            {"maximum_certificate_checks", grant.maximumCertificateChecks},
                            {"tracking_margin", grant.trackingMargin},
                            {"start_seconds", grant.forecast.startSeconds},
                            {"time_step", grant.forecast.timeStep},
                            {"maximum_steps", grant.forecast.maximumSteps},
                            {"goal_hold_seconds", grant.forecast.goalHoldSeconds}}}};
    if (const auto& conflict = prepared.initialConflict) {
        result["initial_conflict"] = {{"first_index", conflict->firstIndex},
                                      {"second_index", conflict->secondIndex},
                                      {"first_fixed", conflict->firstFixed},
                                      {"second_fixed", conflict->secondFixed}};
    }
    return result;
}
void explicitExecutionJson(nlohmann::json& active,
                           const Runner& runner,
                           const Document& document,
                           const char* origin,
                           bool deadline) {
    active["origin"] = origin;
    active["startup_policy_enabled"] = document.reservedExecution.enabled;
    active["enabled"] = true;
    active["status"] = static_cast<unsigned>(runner.reservedExecutionAudit().execution.status);
    active["maximum_workspace_bytes"] = runner.reservedExecutionAudit().maximumBytes;
    // Explicit owners retain an absolute deadline, never a new relative grant.
    active["maximum_seconds"] = nullptr;
    active["deadline_enabled"] = deadline;
}
nlohmann::json initialBrakingJson(const BrakingActorCohortInfo& info) {
    return {{"status", static_cast<unsigned>(info.status)},
            {"published", info.published},
            {"capture_status", static_cast<unsigned>(info.execution)},
            {"reservation_status", static_cast<unsigned>(info.reservation.status)},
            {"members", info.members},
            {"attempts", info.attempts},
            {"physical_steps", info.physicalSteps},
            {"maximum_steps_per_actor", info.maximumStepsPerActor},
            {"failed_actor",
             info.failedActor == std::numeric_limits<std::size_t>::max()
                 ? nlohmann::json(nullptr)
                 : nlohmann::json(info.failedActor)},
            {"begin_seconds", info.beginSeconds},
            {"end_seconds", info.endSeconds},
            {"time_step", info.timeStep},
            {"tracking_margin", info.trackingMargin},
            {"host_mirror_bytes", info.hostMirrorBytes},
            {"deadline_enabled", info.deadlineEnabled}};
}
} // namespace
void saveRunReport(const Document& document,
                   const Runner& runner,
                   const std::filesystem::path& path,
                   bool includeGeometry) {
    if (!runner.reportCurrent(document))
        throw std::runtime_error("Reconstruire avant d'exporter : la scene a change");
    const auto& report = runner.report();
    const auto& routingBudget = runner.routingBudget();
    const bool integrated = std::ranges::any_of(
        runner.actors(), [](const auto& actor) { return static_cast<bool>(actor.model); });
    nlohmann::json data{
        {"avoidance_intent_policy", avoidanceIntentsJson(document.avoidanceIntents)},
        {"avoidance_intent_runtime", avoidanceIntentAuditJson(report.avoidanceIntents)},
        {"report_schema", 1},
        {"retained_routing_memory",
         {{"maximum_bytes", routingBudget ? routingBudget->maximum() : 0},
          {"used_bytes", routingBudget ? routingBudget->used() : 0},
          {"bounded", static_cast<bool>(routingBudget)}}},
        {"scene", documentJson(document)},
        {"verdict", report.failed() ? "failed" : "unverified"},
        {"navigation", verdictName(report.navigation())},
        {"physics", integrated ? "motion_models_only" : "not_simulated"},
        {"motion_model",
         integrated ? "per_agent_native_models" : "kinematic_with_ballistic_and_guided_actions"},
        {"coverage",
         {"native_controller",
          document.reservationsEnabled ? "native_reservations" : "native_avoidance",
          "navigation_support",
          "jolt_source_mesh_sweep",
          "jolt_relative_actor_sweep"}},
        {"not_validated", {"rigid_body_dynamics", "contact_response", "ground_support_force"}},
        {"collision_engine", "Jolt 5.5.0"},
        {"contact_tolerance_m", BodyAudit::penetrationTolerance},
        {"time_step_s", Runner::timeStep},
        {"steps", report.steps},
        {"simulation_s", runner.seconds},
        {"report_start_s", runner.report().startSeconds},
        {"build_ms", runner.buildMs},
        {"build_phases_ms",
         {{"world", runner.buildMetrics.groundMs + runner.buildMetrics.volumeMs},
          {"ground", runner.buildMetrics.groundMs},
          {"volume", runner.buildMetrics.volumeMs},
          {"agent_worlds", runner.buildMetrics.agentGroundMs},
          {"debug", runner.buildMetrics.debugMs},
          {"collision", runner.buildMetrics.collisionMs},
          {"planning", runner.buildMetrics.planningMs}}},
        {"ground_stages_ns",
         {{"raster", runner.buildMetrics.groundStages.rasterizationNanoseconds},
          {"regions", runner.buildMetrics.groundStages.regionsNanoseconds},
          {"detail", runner.buildMetrics.groundStages.detailMeshNanoseconds},
          {"links", runner.buildMetrics.groundStages.linksNanoseconds}}},
        {"last_step_ms", runner.stepMs},
        {"last_audit_ms", report.auditMs},
        {"error", report.error},
        {"agents", nlohmann::json::array()}};
    const auto pointJson = [](Vec3 p) { return nlohmann::json::array({p.x, p.y, p.z}); };
    data["arrival_placement"] = {{"policy", arrivalPlacementJson(document.arrivalPlacement)},
                                 {"status", static_cast<unsigned>(runner.arrivalPlacement.status)},
                                 {"applied", runner.arrivalPlacement.applied},
                                 {"participants", runner.arrivalPlacement.participants},
                                 {"prepared_routes", runner.arrivalPlacement.preparedRoutes},
                                 {"preparation_bytes", runner.arrivalPlacement.preparationBytes}};
    if (document.arrivalPlacement.allowRestedRetarget) {
        const auto& recovery = runner.restedRetarget;
        data["rested_retarget"] = {{"status", static_cast<unsigned>(recovery.status)},
                                   {"proposal", static_cast<unsigned>(recovery.proposal)},
                                   {"phase", static_cast<unsigned>(recovery.phase)},
                                   {"attempts", recovery.attempts},
                                   {"braking_frames", recovery.brakingFrames},
                                   {"braking_forecast_steps", recovery.brakingForecastSteps},
                                   {"publications", recovery.publications},
                                   {"endpoints", recovery.endpoints},
                                   {"peak_preparation_bytes", recovery.peakPreparationBytes}};
    }
    if (document.arrivalPlacement.allowStationaryGuidance) {
        const auto& recovery = runner.stationaryGuidance;
        // Preparation diagnostics only. Native stalled/first_failure and strict safety
        // verdicts are preserved even if later continuation reaches the destination.
        data["stationary_guidance"] = {{"status", static_cast<unsigned>(recovery.status)},
                                       {"proposal", static_cast<unsigned>(recovery.proposal)},
                                       {"phase", static_cast<unsigned>(recovery.phase)},
                                       {"attempts", recovery.attempts},
                                       {"braking_frames", recovery.brakingFrames},
                                       {"braking_forecast_steps", recovery.brakingForecastSteps},
                                       {"publications", recovery.publications},
                                       {"endpoints", recovery.endpoints},
                                       {"peak_preparation_bytes", recovery.peakPreparationBytes}};
        if (recovery.lastPreparation) {
            const auto& last = *recovery.lastPreparation;
            auto& info = data["stationary_guidance"]["movement_preparation"];
            info = {{"status", static_cast<unsigned>(last.status)},
                    {"physical_steps", recovery.preparationForecastSteps},
                    {"mode_attempts", recovery.preparationModeAttempts},
                    {"last_physical_steps", last.physicalSteps},
                    {"last_segment_queries", last.segmentQueries}};
            if (last.selected)
                info["last_selected_mode"] = static_cast<std::int32_t>(*last.selected);
            if (last.refusal)
                info["last_refusal"] = static_cast<unsigned>(*last.refusal);
        }
    }
    data["actor_frame_publication"] =
        actorFramePublicationJson(runner.publicationStorage(), document);
    data["reserved_execution"] =
        reservedExecutionJson(runner.reservedExecutionAudit(), document.reservedExecution);
    const auto& cohort = runner.stationaryCohort;
    if (cohort.requestedGrant) {
        data["cohort_preparation"] = cohortPreparationJson(cohort);
        if (cohort.published)
            explicitExecutionJson(data["reserved_execution"],
                                  runner,
                                  document,
                                  "stationary_cohort",
                                  cohort.deadlineEnabled);
    }
    if (cohort.inheritedWork) {
        const auto workJson = [](const CohortPreparationWork& work) {
            return nlohmann::json{{"physical_steps", work.physicalSteps},
                                  {"orders", work.orders},
                                  {"certificate_checks", work.certificateChecks}};
        };
        data["cohort_preparation"]["inherited_work"] = workJson(*cohort.inheritedWork);
        data["cohort_preparation"]["consumed_work"] = workJson(*cohort.consumedWork);
        data["cohort_preparation"]["unaccounted_work"] = cohort.unaccountedWork;
    }
    if (runner.initialBraking.requested) {
        data["initial_braking"] = initialBrakingJson(runner.initialBraking);
        data["initial_braking"]["transferred"] = runner.initialBraking.transferred;
        if (runner.initialBraking.published && !runner.initialBraking.transferred)
            explicitExecutionJson(data["reserved_execution"],
                                  runner,
                                  document,
                                  "initial_braking",
                                  runner.initialBraking.deadlineEnabled);
    }
    const auto& formed = runner.formationResult;
    data["formation"] = {{"program", document.formation},
                         {"status", static_cast<unsigned>(formed.status)},
                         {"shape", static_cast<unsigned>(formed.shape)},
                         {"columns", formed.columns},
                         {"narrowed", formed.narrowed},
                         {"evaluations", formed.evaluations},
                         {"total_cost_seconds", formed.totalCost},
                         {"calculation_ms", runner.formationMs},
                         {"failed_agent", runner.formationFailedAgent},
                         {"failed_slot", runner.formationFailedSlot},
                         {"forecast_steps", runner.formationForecastSteps},
                         {"routing_cold_queries", runner.formationRoutingColdQueries},
                         {"routing_warm_queries", runner.formationRoutingWarmQueries},
                         {"targets", nlohmann::json::array()},
                         {"costs_seconds", runner.formationCosts},
                         {"cost_agent_ids", runner.formationAgents},
                         {"assignments", nlohmann::json::array()}};
    for (const auto& target : runner.formationTargets)
        data["formation"]["targets"].push_back({{"slot", target.id},
                                                {"position", pointJson(target.position)},
                                                {"clearance", target.clearance}});
    for (const auto& assignment : formed.assignments)
        data["formation"]["assignments"].push_back({{"agent", assignment.agent},
                                                    {"slot", assignment.slot},
                                                    {"position", pointJson(assignment.position)},
                                                    {"cost_seconds", assignment.cost}});
    const auto& moving = runner.movingFormationResult;
    data["moving_formation"] = {
        {"enabled", document.formation.enabled && document.formation.moving},
        {"status", static_cast<unsigned>(moving.status)},
        {"failure", static_cast<unsigned>(moving.failure)},
        {"failed_agent", moving.failedAgent},
        {"failed_frame", moving.failedFrame},
        {"checks", moving.checks},
        {"steps", moving.steps},
        {"legs", moving.legs},
        {"restoration",
         {{"attempted", moving.restoration.attempted},
          {"status", static_cast<unsigned>(moving.restoration.status)},
          {"failure", static_cast<unsigned>(moving.restoration.failure)}}},
        {"frames", nlohmann::json::array()}};
    for (const auto& frame : moving.frames)
        data["moving_formation"]["frames"].push_back(
            {{"origin", pointJson(frame.frame.translation)},
             {"seconds", frame.seconds},
             {"measured_width", frame.measuredWidth},
             {"selected_width", frame.selectedWidth},
             {"columns", frame.columns},
             {"narrowed", frame.narrowed}});
    data["reservations"] = {
        {"enabled", document.reservationsEnabled},
        {"tracking_margin", document.reservationRecovery.trackingMargin},
        {"delay_departure", document.reservationRecovery.delayDeparture},
        {"maximum_priority_orders", document.reservationRecovery.maximumPriorityOrders},
        {"automatic_recovery", document.reservationAutomaticRecovery},
        {"brake_on_conflict", document.reservationBrakeOnConflict},
        {"configured_braking", document.reservationRecovery.braking},
        {"maximum_agents", document.reservationRecovery.maximumAgents},
        {"maximum_points", document.reservationRecovery.maximumPoints},
        {"maximum_steps", document.reservationRecovery.maximumSteps},
        {"goal_hold_seconds", document.reservationRecovery.goalHoldSeconds},
        {"maximum_delay_steps", document.reservationDelaySteps},
        {"delay_step_seconds", document.reservationDelayStepSeconds},
        {"recovery_attempts", runner.reservationRecoveryAttempts},
        {"recovery_successes", runner.reservationRecoverySuccesses},
        {"recovery_ms", runner.reservationRecoveryMs},
        {"recovery_seconds", runner.reservationRecoverySeconds},
        {"recovery_braking", runner.reservationRecoveryBraking},
        {"agents", nlohmann::json::array()}};
    const auto timing = reservationSettings(document);
    data["reservations"]["configured_maximum_delay_seconds"] =
        timing ? nlohmann::json(static_cast<double>(timing->maximumDelaySteps)
                                * timing->delayStepSeconds)
               : nlohmann::json(nullptr);
    data["reservations"].update(reservationCbsJson(document.reservationRecovery));
    data["reservations"]["route_catalog"] = reservationRouteCatalogJson(
        document.reservationRouteCatalogEnabled, document.reservationRouteCatalog);
    const auto& catalog = runner.reservationCatalog;
    data["reservations"]["catalog_result"] = {
        {"status", static_cast<unsigned>(catalog.catalog.recovery.status)},
        {"selected_routes", catalog.catalog.selectedRoutes},
        {"fine_queries", catalog.fineQueries},
        {"prepared_routes", catalog.preparedRoutes},
        {"preparation_bytes", catalog.peakRetainedPreparationBytes},
        {"admitted_nodes", catalog.catalog.metrics.highLevelAdmissions},
        {"expansions", catalog.catalog.metrics.expansions},
        {"conflicts", catalog.catalog.metrics.conflictWitnesses},
        {"search_bytes", catalog.catalog.metrics.peakAdmittedBytes},
        {"arrival_seconds", catalog.catalog.metrics.totalArrivalSeconds}};
    for (std::size_t i = 0; i < runner.actors().size(); ++i) {
        const auto& actor = runner.actors()[i];
        if (!actor.reservation)
            continue;
        nlohmann::json row{{"index", i},
                           {"radius", actor.reservation->radius},
                           {"offset", pointJson(actor.reservation->centerOffset)},
                           {"status", static_cast<unsigned>(actor.reservationResult.status)},
                           {"other_agent", actor.reservationResult.otherAgent},
                           {"conflict_seconds", actor.reservationResult.seconds},
                           {"points", nlohmann::json::array()}};
        for (const auto& point : actor.reservedPoints)
            row["points"].push_back(
                {{"position", pointJson(point.position)}, {"seconds", point.seconds}});
        data["reservations"]["agents"].push_back(std::move(row));
    }
    data["traffic"] = {{"enabled", document.trafficEnabled},
                       {"group_routing", document.groupTraffic},
                       {"group_forecast_time_step", Runner::timeStep},
                       {"collections", runner.trafficCollections},
                       {"observations", nlohmann::json::array()}};
    for (const auto& row : runner.trafficObservations())
        data["traffic"]["observations"].push_back({{"id", row.id},
                                                   {"min", pointJson(row.bounds.min)},
                                                   {"max", pointJson(row.bounds.max)},
                                                   {"pressure", row.pressure},
                                                   {"seconds", row.seconds}});
    if (includeGeometry) {
        data["inspections"] = nlohmann::json::array();
        for (const auto* snapshot : runner.inspections()) {
            nlohmann::json capture{{"status", snapshot->status},
                                   {"domain", snapshot->domain.value()},
                                   {"source", snapshot->source},
                                   {"revision", snapshot->revision},
                                   {"reference_frame", snapshot->referenceFrame},
                                   {"frame_revision", snapshot->frameRevision},
                                   {"supported_layers", snapshot->supported},
                                   {"available_layers", snapshot->available},
                                   {"truncated_layers", snapshot->truncated},
                                   {"work_items", snapshot->workItems},
                                   {"primitives", nlohmann::json::array()}};
            for (const auto& primitive : snapshot->primitives) {
                auto points = nlohmann::json::array();
                for (std::size_t i = 0; i < inspectionPointCount(primitive.kind); ++i)
                    points.push_back(pointJson(primitive.points[i]));
                capture["primitives"].push_back({{"kind", primitive.kind},
                                                 {"layer", primitive.layer},
                                                 {"source", primitive.source},
                                                 {"reference", primitive.reference},
                                                 {"region", primitive.region},
                                                 {"points", std::move(points)}});
            }
            data["inspections"].push_back(std::move(capture));
        }
        data["source_geometry"] = nlohmann::json::array();
        for (const auto& triangle : document.triangles)
            data["source_geometry"].push_back(
                {pointJson(triangle.a), pointJson(triangle.b), pointJson(triangle.c)});
    }
    std::vector<const RetainedActorRouting*> flowFields;
    if (includeGeometry)
        data["flow_fields"] = nlohmann::json::array();
    for (std::size_t i = 0; i < report.agents.size(); ++i) {
        const auto& actor = report.agents[i];
        const auto& state = runner.actors()[i];
        nlohmann::json item{
            {"index", i},
            {"name", document.actors[i].name},
            {"navigation", verdictName(actor.navigation)},
            {"body",
             actor.bodyFailed   ? "failed"
             : actor.bodyChecks ? "checked_samples"
                                : "not_checked"},
            {"body_checks", actor.bodyChecks},
            {"body_failed", actor.bodyFailed},
            // A later observed arrival cannot erase an earlier progress failure.
            {"terminal_observed",
             state.parked && state.arrived && state.velocity == Vec3{}
                 && state.acceleration == Vec3{}},
            {"distance_m", actor.distance},
            {"maximum_speed_m_s", actor.maximumSpeed},
            {"maximum_acceleration_m_s2", actor.maximumAcceleration},
            {"maximum_jerk_m_s3", actor.maximumJerk},
            {"active_s", actor.activeSeconds},
            {"reserved_braking_s", actor.reservedBrakingSeconds},
            {"slow_s", actor.slowSeconds},
            {"longest_slow_s", actor.longestSlowSeconds},
            {"slow_speed_ratio", .2},
            {"arrival_s",
             actor.arrivalSeconds ? nlohmann::json(*actor.arrivalSeconds)
                                  : nlohmann::json(nullptr)},
            {"completed_legs", state.completedLegs},
            {"completed_cycles", state.completedCycles},
            {"completed_actions",
             state.previousActions + (state.actions ? state.actions->completedActions() : 0)},
            {"query_ms", state.queryMs},
            {"traffic_routing",
             {{"decision", static_cast<unsigned>(state.trafficResult.decision)},
              {"status", static_cast<unsigned>(state.trafficResult.status)},
              {"current_seconds", state.trafficResult.currentSeconds},
              {"candidate_seconds", state.trafficResult.candidateSeconds},
              {"forecast_steps", state.trafficResult.forecastSteps},
              {"checks", state.trafficChecks},
              {"switches", state.trafficSwitches},
              {"last_check_ms", state.trafficMs}}},
            {"query_status", static_cast<int>(state.route.status)},
            {"expanded_nodes", state.route.path.expandedNodes},
            {"query_message", state.route.message},
            {"first_failure", nullptr},
            {"trail", nlohmann::json::array()}};
        item["incremental"] = {{"settings", document.actors[i].incremental},
                               {"flow", document.actors[i].incrementalFlow},
                               {"status", static_cast<unsigned>(state.retainedInfo.status)},
                               {"nodes", state.retainedInfo.nodeCount},
                               {"portals", state.retainedInfo.portalCount},
                               {"expanded", state.retainedInfo.expandedNodes},
                               {"reused", state.retainedInfo.reusedNodes},
                               {"queued", state.retainedInfo.queuedNodes}};
        if (includeGeometry && state.retainedRouting && state.retainedRouting->field) {
            const auto* routing = state.retainedRouting.get();
            auto found = std::ranges::find(flowFields, routing);
            const auto index = static_cast<std::size_t>(found - flowFields.begin());
            item["incremental"]["field_index"] = index;
            if (found == flowFields.end()) {
                flowFields.push_back(routing);
                const auto& field = *routing->field;
                auto cells = nlohmann::json::array();
                const auto count = std::min(field.entries.size(), document.view.maximumPrimitives);
                for (std::size_t cell = 0; cell < count; ++cell) {
                    const auto& entry = field.entries[cell];
                    cells.push_back({{"node", entry.node},
                                     {"next", entry.next},
                                     {"reachable", entry.reachable},
                                     {"cost", entry.cost},
                                     {"position", pointJson(entry.position)},
                                     {"direction", pointJson(entry.direction)}});
                }
                data["flow_fields"].push_back({{"domain", routing->provider->domain().value()},
                                               {"goal", pointJson(routing->goal)},
                                               {"generation", field.info.generation},
                                               {"status", static_cast<unsigned>(field.info.status)},
                                               {"truncated", count != field.entries.size()},
                                               {"cells", std::move(cells)}});
            }
        }
        item["effective_query"] =
            state.effectiveQuery ? nlohmann::json(*state.effectiveQuery) : nlohmann::json(nullptr);
        item["dynamics"] = document.actors[i].dynamics;
        item["motion_model"] =
            state.model ? nlohmann::json(state.model->name()) : nlohmann::json(nullptr);
        item["motion_state"] =
            state.model ? dynamicsFrameJson(state.dynamics) : nlohmann::json(nullptr);
        item["rejected_motion"] = state.proposedDynamics && report.failed()
                                      ? dynamicsFrameJson(*state.proposedDynamics)
                                      : nlohmann::json(nullptr);
        for (const auto point : state.trail)
            item["trail"].push_back({point.x, point.y, point.z});
        const auto capabilities = runner.queryCapabilities(i);
        item["query_capabilities"] = {{"native_algorithms", capabilities.nativeAlgorithms},
                                      {"adapted_algorithms", capabilities.adaptedAlgorithms},
                                      {"supported_features", capabilities.supported},
                                      {"adapted_features", capabilities.adapted},
                                      {"unavailable_features", capabilities.unavailable}};
        item["route"] = nlohmann::json::array();
        if (document.arrivalPlacement.allowRestedRetarget)
            item["rested_retargeted"] = state.restedRetargeted;
        if (document.arrivalPlacement.allowStationaryGuidance) {
            item["stationary_guided"] = state.stationaryGuided;
            if (state.stationaryGuided) {
                item["active_prediction_mode"] =
                    static_cast<std::int32_t>(state.controller.predictionMode());
                const auto diagnostic = stationaryGuidanceDiagnostics(state.controller);
                item["stationary_guidance_work"] = {
                    {"retained", diagnostic.retained},
                    {"status", static_cast<unsigned>(diagnostic.status)},
                    {"broad_visits", diagnostic.work.broadVisits},
                    {"pair_checks", diagnostic.work.pairChecks},
                    {"terrain_checks", diagnostic.work.terrainChecks},
                    {"preparation_pair_limit", diagnostic.maximumPairChecks},
                    {"preparation_pair_checks", diagnostic.preparationPairChecks}};
                auto& execution = item["stationary_guidance_path"] = nlohmann::json::array();
                for (const auto& point : state.controller.path().points)
                    execution.push_back(pointJson(point.position));
            }
        }
        for (const auto& point : state.route.path.points)
            item["route"].push_back({point.position.x, point.position.y, point.position.z});
        item["action_guides"] = nlohmann::json::array();
        if (state.preview) {
            item["curve_length_m"] = state.preview->length;
            item["curve_maximum_curvature_m_inv"] = state.preview->maximumCurvature;
            item["curve_bending_energy_m_inv"] = state.preview->bendingEnergy;
            item["curve_preview_truncated"] = state.preview->truncated;
            if (includeGeometry) {
                item["curves"] = nlohmann::json::array();
                for (const auto& span : state.preview->spans) {
                    auto points = nlohmann::json::array();
                    for (const auto point : span)
                        points.push_back(pointJson(point));
                    item["curves"].push_back(std::move(points));
                }
            }
        }
        if (includeGeometry) {
            item["corridor"] = nlohmann::json::array();
            item["corridor_spans"] = nlohmann::json::array();
            for (const auto& span : state.route.path.topology) {
                if (!span.geometry.snapshot)
                    continue;
                const auto& snapshot = *span.geometry.snapshot;
                item["corridor_spans"].push_back(
                    {{"domain", snapshot.domain.value()},
                     {"source", snapshot.source},
                     {"revision", snapshot.revision},
                     {"reference_frame", snapshot.referenceFrame},
                     {"frame_revision", snapshot.frameRevision},
                     {"geometry",
                      snapshot.geometry == rgn::NavigationCorridorGeometry::volume ? "volume"
                                                                                   : "surface"},
                     {"first_path_point", span.firstPathPoint},
                     {"last_path_point", span.lastPathPoint},
                     {"first_triangle", item["corridor"].size()},
                     {"triangle_count", span.geometry.triangles().size()},
                     {"cell_count", span.geometry.cells().size()}});
                for (const auto& triangle : span.geometry.triangles()) {
                    const auto& vertices = span.geometry.snapshot->vertices;
                    item["corridor"].push_back({pointJson(vertices[triangle[0]]),
                                                pointJson(vertices[triangle[1]]),
                                                pointJson(vertices[triangle[2]])});
                }
            }
        }
        if (state.actions)
            for (const auto& guide : state.actions->guides()) {
                auto points = nlohmann::json::array();
                for (const auto point : guide)
                    points.push_back({point.x, point.y, point.z});
                item["action_guides"].push_back(std::move(points));
            }
        if (actor.failure) {
            const auto& failure = *actor.failure;
            item["first_failure"] = {
                {"code", failure.code},
                {"explanation", failure.explanation},
                {"step", failure.step},
                {"seconds", failure.seconds},
                {"position", {failure.position.x, failure.position.y, failure.position.z}},
                {"penetration_m", failure.penetration}};
        }
        if (state.arrivalSubset)
            item["arrival_subset"] = {{"position", pointJson(state.arrivalSubset->position)},
                                      {"tolerance", state.arrivalSubset->tolerance}};
        data["agents"].push_back(std::move(item));
    }
    writeJson(data, path);
}
} // namespace rgn_editor
#include <vector>

#include <rgn_editor/retained_routing.h>
