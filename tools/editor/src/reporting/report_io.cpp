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
#include "../serialization/keys/report_keys.h"
#include "../serialization/reservation_cbs_json.h"
#include "../serialization/reservation_route_catalog_json.h"
#include "../serialization/settings_json.h" // IWYU pragma: keep -- ADL query policy codec.

namespace rgn_editor {
namespace report_fields = rgn_editor::serialization_keys::report;
} // namespace rgn_editor

namespace rgn_editor {
namespace {
// Value transport only: no owner mutation, sampling, allocation admission or
// motion selection. Absence of a ledger remains JSON null, never zero usage.
nlohmann::json actorFramePublicationJson(const ActorPublicationWorkspaceInfo& publication,
                                         const Document& document) {
    return {{report_fields::workspace_present, publication.present},
            {report_fields::ledger_enabled, publication.ledgerEnabled},
            {report_fields::staging_bytes, publication.stagingBytes},
            {report_fields::admitted_bytes,
             publication.ledgerEnabled ? nlohmann::json(publication.usedBytes)
                                       : nlohmann::json(nullptr)},
            {report_fields::maximum_workspace_bytes, document.publicationWorkspaceBytes},
            {report_fields::committed_frames, publication.committedFrames},
            {report_fields::maximum_trail_points, document.maximumTrailPoints}};
}
nlohmann::json reservedExecutionJson(const ActorContinuationAudit& audit,
                                     const ActorContinuationPolicy& policy) {
    const auto& execution = audit.execution;
    return {
        {report_fields::enabled, policy.enabled},
        {report_fields::retained, audit.retained},
        {report_fields::status,
         policy.enabled ? nlohmann::json(static_cast<unsigned>(execution.status))
                        : nlohmann::json(nullptr)},
        {report_fields::active, execution.active},
        {report_fields::members, execution.members},
        {report_fields::controlled, execution.controlled},
        {report_fields::authorized_frames, execution.steps},
        {report_fields::applied_frames, audit.appliedFrames},
        {report_fields::next_seconds, execution.nextSeconds},
        {report_fields::ledger_enabled, audit.ledgerEnabled},
        {report_fields::admitted_bytes,
         audit.ledgerEnabled ? nlohmann::json(audit.admittedBytes) : nlohmann::json(nullptr)},
        {report_fields::maximum_workspace_bytes, policy.maximumWorkspaceBytes},
        {report_fields::maximum_seconds, policy.maximumSeconds},
        {report_fields::failure_identity, execution.identity},
        {report_fields::reservation_status, static_cast<unsigned>(execution.reservation.status)},
        {report_fields::supports_hot_rebuild, false},
        {report_fields::host_contract, "exact_kinematic_reserved_once_idle"}};
}
nlohmann::json cohortPreparationJson(const StationaryActorCohortInfo& cohort) {
    const auto& grant = *cohort.requestedGrant;
    const auto& prepared = cohort.preparation;
    nlohmann::json result{
        {report_fields::status, static_cast<unsigned>(cohort.status)},
        {report_fields::published, cohort.published},
        {report_fields::capture_status, static_cast<unsigned>(cohort.execution)},
        {report_fields::reservation_status, static_cast<unsigned>(cohort.reservation.status)},
        {report_fields::moving_members, prepared.members},
        {report_fields::orders, prepared.orders},
        {report_fields::physical_steps, prepared.physicalSteps},
        {report_fields::certificate_checks, prepared.certificateChecks},
        {report_fields::host_mirror_bytes, cohort.hostMirrorBytes},
        {report_fields::deadline_enabled, cohort.deadlineEnabled},
        {report_fields::requested_grant,
         {{report_fields::maximum_bodies, grant.maximumBodies},
          {report_fields::maximum_orders, grant.maximumOrders},
          {report_fields::maximum_certificate_checks, grant.maximumCertificateChecks},
          {report_fields::tracking_margin, grant.trackingMargin},
          {report_fields::start_seconds, grant.forecast.startSeconds},
          {report_fields::time_step, grant.forecast.timeStep},
          {report_fields::maximum_steps, grant.forecast.maximumSteps},
          {report_fields::goal_hold_seconds, grant.forecast.goalHoldSeconds}}}};
    if (const auto& conflict = prepared.initialConflict) {
        result[report_fields::initial_conflict] = {
            {report_fields::first_index, conflict->firstIndex},
            {report_fields::second_index, conflict->secondIndex},
            {report_fields::first_fixed, conflict->firstFixed},
            {report_fields::second_fixed, conflict->secondFixed}};
    }
    return result;
}
void explicitExecutionJson(nlohmann::json& active,
                           const Runner& runner,
                           const Document& document,
                           const char* origin,
                           bool deadline) {
    active[report_fields::origin] = origin;
    active[report_fields::startup_policy_enabled] = document.reservedExecution.enabled;
    active[report_fields::enabled] = true;
    active[report_fields::status] =
        static_cast<unsigned>(runner.reservedExecutionAudit().execution.status);
    active[report_fields::maximum_workspace_bytes] = runner.reservedExecutionAudit().maximumBytes;
    // Explicit owners retain an absolute deadline, never a new relative grant.
    active[report_fields::maximum_seconds] = nullptr;
    active[report_fields::deadline_enabled] = deadline;
}
nlohmann::json initialBrakingJson(const BrakingActorCohortInfo& info) {
    return {{report_fields::status, static_cast<unsigned>(info.status)},
            {report_fields::published, info.published},
            {report_fields::capture_status, static_cast<unsigned>(info.execution)},
            {report_fields::reservation_status, static_cast<unsigned>(info.reservation.status)},
            {report_fields::members, info.members},
            {report_fields::attempts, info.attempts},
            {report_fields::physical_steps, info.physicalSteps},
            {report_fields::maximum_steps_per_actor, info.maximumStepsPerActor},
            {report_fields::failed_actor,
             info.failedActor == std::numeric_limits<std::size_t>::max()
                 ? nlohmann::json(nullptr)
                 : nlohmann::json(info.failedActor)},
            {report_fields::begin_seconds, info.beginSeconds},
            {report_fields::end_seconds, info.endSeconds},
            {report_fields::time_step, info.timeStep},
            {report_fields::tracking_margin, info.trackingMargin},
            {report_fields::host_mirror_bytes, info.hostMirrorBytes},
            {report_fields::deadline_enabled, info.deadlineEnabled}};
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
        {report_fields::avoidance_intent_policy, avoidanceIntentsJson(document.avoidanceIntents)},
        {report_fields::avoidance_intent_runtime,
         avoidanceIntentAuditJson(report.avoidanceIntents)},
        {report_fields::report_schema, 1},
        {report_fields::retained_routing_memory,
         {{report_fields::maximum_bytes, routingBudget ? routingBudget->maximum() : 0},
          {report_fields::used_bytes, routingBudget ? routingBudget->used() : 0},
          {report_fields::bounded, static_cast<bool>(routingBudget)}}},
        {report_fields::scene, documentJson(document)},
        {report_fields::verdict, report.failed() ? "failed" : "unverified"},
        {report_fields::navigation, verdictName(report.navigation())},
        {report_fields::physics, integrated ? "motion_models_only" : "not_simulated"},
        {report_fields::motion_model,
         integrated ? "per_agent_native_models" : "kinematic_with_ballistic_and_guided_actions"},
        {report_fields::coverage,
         {"native_controller",
          document.reservationsEnabled ? "native_reservations" : "native_avoidance",
          "navigation_support",
          "jolt_source_mesh_sweep",
          "jolt_relative_actor_sweep"}},
        {report_fields::not_validated,
         {"rigid_body_dynamics", "contact_response", "ground_support_force"}},
        {report_fields::collision_engine, "Jolt 5.5.0"},
        {report_fields::contact_tolerance_m, BodyAudit::penetrationTolerance},
        {report_fields::time_step_s, Runner::timeStep},
        {report_fields::steps, report.steps},
        {report_fields::simulation_s, runner.seconds},
        {report_fields::report_start_s, runner.report().startSeconds},
        {report_fields::build_ms, runner.buildMs},
        {report_fields::build_phases_ms,
         {{report_fields::world, runner.buildMetrics.groundMs + runner.buildMetrics.volumeMs},
          {report_fields::ground, runner.buildMetrics.groundMs},
          {report_fields::volume, runner.buildMetrics.volumeMs},
          {report_fields::agent_worlds, runner.buildMetrics.agentGroundMs},
          {report_fields::debug, runner.buildMetrics.debugMs},
          {report_fields::collision, runner.buildMetrics.collisionMs},
          {report_fields::planning, runner.buildMetrics.planningMs}}},
        {report_fields::ground_stages_ns,
         {{report_fields::raster, runner.buildMetrics.groundStages.rasterizationNanoseconds},
          {report_fields::regions, runner.buildMetrics.groundStages.regionsNanoseconds},
          {report_fields::detail, runner.buildMetrics.groundStages.detailMeshNanoseconds},
          {report_fields::links, runner.buildMetrics.groundStages.linksNanoseconds}}},
        {report_fields::last_step_ms, runner.stepMs},
        {report_fields::last_audit_ms, report.auditMs},
        {report_fields::error, report.error},
        {report_fields::agents, nlohmann::json::array()}};
    const auto pointJson = [](Vec3 p) { return nlohmann::json::array({p.x, p.y, p.z}); };
    data[report_fields::arrival_placement] = {
        {report_fields::policy, arrivalPlacementJson(document.arrivalPlacement)},
        {report_fields::status, static_cast<unsigned>(runner.arrivalPlacement.status)},
        {report_fields::applied, runner.arrivalPlacement.applied},
        {report_fields::participants, runner.arrivalPlacement.participants},
        {report_fields::prepared_routes, runner.arrivalPlacement.preparedRoutes},
        {report_fields::preparation_bytes, runner.arrivalPlacement.preparationBytes}};
    if (document.arrivalPlacement.allowRestedRetarget) {
        const auto& recovery = runner.restedRetarget;
        data[report_fields::rested_retarget] = {
            {report_fields::status, static_cast<unsigned>(recovery.status)},
            {report_fields::proposal, static_cast<unsigned>(recovery.proposal)},
            {report_fields::phase, static_cast<unsigned>(recovery.phase)},
            {report_fields::attempts, recovery.attempts},
            {report_fields::braking_frames, recovery.brakingFrames},
            {report_fields::braking_forecast_steps, recovery.brakingForecastSteps},
            {report_fields::publications, recovery.publications},
            {report_fields::endpoints, recovery.endpoints},
            {report_fields::peak_preparation_bytes, recovery.peakPreparationBytes}};
    }
    if (document.arrivalPlacement.allowStationaryGuidance) {
        const auto& recovery = runner.stationaryGuidance;
        // Preparation diagnostics only. Native stalled/first_failure and strict safety
        // verdicts are preserved even if later continuation reaches the destination.
        data[report_fields::stationary_guidance] = {
            {report_fields::status, static_cast<unsigned>(recovery.status)},
            {report_fields::proposal, static_cast<unsigned>(recovery.proposal)},
            {report_fields::phase, static_cast<unsigned>(recovery.phase)},
            {report_fields::attempts, recovery.attempts},
            {report_fields::braking_frames, recovery.brakingFrames},
            {report_fields::braking_forecast_steps, recovery.brakingForecastSteps},
            {report_fields::publications, recovery.publications},
            {report_fields::endpoints, recovery.endpoints},
            {report_fields::peak_preparation_bytes, recovery.peakPreparationBytes}};
        if (recovery.lastPreparation) {
            const auto& last = *recovery.lastPreparation;
            auto& info =
                data[report_fields::stationary_guidance][report_fields::movement_preparation];
            info = {{report_fields::status, static_cast<unsigned>(last.status)},
                    {report_fields::physical_steps, recovery.preparationForecastSteps},
                    {report_fields::mode_attempts, recovery.preparationModeAttempts},
                    {report_fields::last_physical_steps, last.physicalSteps},
                    {report_fields::last_segment_queries, last.segmentQueries}};
            if (last.selected)
                info[report_fields::last_selected_mode] = static_cast<std::int32_t>(*last.selected);
            if (last.refusal)
                info[report_fields::last_refusal] = static_cast<unsigned>(*last.refusal);
        }
    }
    data[report_fields::actor_frame_publication] =
        actorFramePublicationJson(runner.publicationStorage(), document);
    data[report_fields::reserved_execution] =
        reservedExecutionJson(runner.reservedExecutionAudit(), document.reservedExecution);
    const auto& cohort = runner.stationaryCohort;
    if (cohort.requestedGrant) {
        data[report_fields::cohort_preparation] = cohortPreparationJson(cohort);
        if (cohort.published)
            explicitExecutionJson(data[report_fields::reserved_execution],
                                  runner,
                                  document,
                                  "stationary_cohort",
                                  cohort.deadlineEnabled);
    }
    if (cohort.inheritedWork) {
        const auto workJson = [](const CohortPreparationWork& work) {
            return nlohmann::json{{report_fields::physical_steps, work.physicalSteps},
                                  {report_fields::orders, work.orders},
                                  {report_fields::certificate_checks, work.certificateChecks}};
        };
        data[report_fields::cohort_preparation][report_fields::inherited_work] =
            workJson(*cohort.inheritedWork);
        data[report_fields::cohort_preparation][report_fields::consumed_work] =
            workJson(*cohort.consumedWork);
        data[report_fields::cohort_preparation][report_fields::unaccounted_work] =
            cohort.unaccountedWork;
    }
    if (runner.initialBraking.requested) {
        data[report_fields::initial_braking] = initialBrakingJson(runner.initialBraking);
        data[report_fields::initial_braking][report_fields::transferred] =
            runner.initialBraking.transferred;
        if (runner.initialBraking.published && !runner.initialBraking.transferred)
            explicitExecutionJson(data[report_fields::reserved_execution],
                                  runner,
                                  document,
                                  "initial_braking",
                                  runner.initialBraking.deadlineEnabled);
    }
    const auto& formed = runner.formationResult;
    data[report_fields::formation] = {
        {report_fields::program, document.formation},
        {report_fields::status, static_cast<unsigned>(formed.status)},
        {report_fields::shape, static_cast<unsigned>(formed.shape)},
        {report_fields::columns, formed.columns},
        {report_fields::narrowed, formed.narrowed},
        {report_fields::evaluations, formed.evaluations},
        {report_fields::total_cost_seconds, formed.totalCost},
        {report_fields::calculation_ms, runner.formationMs},
        {report_fields::failed_agent, runner.formationFailedAgent},
        {report_fields::failed_slot, runner.formationFailedSlot},
        {report_fields::forecast_steps, runner.formationForecastSteps},
        {report_fields::routing_cold_queries, runner.formationRoutingColdQueries},
        {report_fields::routing_warm_queries, runner.formationRoutingWarmQueries},
        {report_fields::targets, nlohmann::json::array()},
        {report_fields::costs_seconds, runner.formationCosts},
        {report_fields::cost_agent_ids, runner.formationAgents},
        {report_fields::assignments, nlohmann::json::array()}};
    for (const auto& target : runner.formationTargets)
        data[report_fields::formation][report_fields::targets].push_back(
            {{report_fields::slot, target.id},
             {report_fields::position, pointJson(target.position)},
             {report_fields::clearance, target.clearance}});
    for (const auto& assignment : formed.assignments)
        data[report_fields::formation][report_fields::assignments].push_back(
            {{report_fields::agent, assignment.agent},
             {report_fields::slot, assignment.slot},
             {report_fields::position, pointJson(assignment.position)},
             {report_fields::cost_seconds, assignment.cost}});
    const auto& moving = runner.movingFormationResult;
    data[report_fields::moving_formation] = {
        {report_fields::enabled, document.formation.enabled && document.formation.moving},
        {report_fields::status, static_cast<unsigned>(moving.status)},
        {report_fields::failure, static_cast<unsigned>(moving.failure)},
        {report_fields::failed_agent, moving.failedAgent},
        {report_fields::failed_frame, moving.failedFrame},
        {report_fields::checks, moving.checks},
        {report_fields::steps, moving.steps},
        {report_fields::legs, moving.legs},
        {report_fields::restoration,
         {{report_fields::attempted, moving.restoration.attempted},
          {report_fields::status, static_cast<unsigned>(moving.restoration.status)},
          {report_fields::failure, static_cast<unsigned>(moving.restoration.failure)}}},
        {report_fields::frames, nlohmann::json::array()}};
    for (const auto& frame : moving.frames)
        data[report_fields::moving_formation][report_fields::frames].push_back(
            {{report_fields::origin, pointJson(frame.frame.translation)},
             {report_fields::seconds, frame.seconds},
             {report_fields::measured_width, frame.measuredWidth},
             {report_fields::selected_width, frame.selectedWidth},
             {report_fields::columns, frame.columns},
             {report_fields::narrowed, frame.narrowed}});
    data[report_fields::reservations] = {
        {report_fields::enabled, document.reservationsEnabled},
        {report_fields::tracking_margin, document.reservationRecovery.trackingMargin},
        {report_fields::delay_departure, document.reservationRecovery.delayDeparture},
        {report_fields::maximum_priority_orders,
         document.reservationRecovery.maximumPriorityOrders},
        {report_fields::automatic_recovery, document.reservationAutomaticRecovery},
        {report_fields::brake_on_conflict, document.reservationBrakeOnConflict},
        {report_fields::configured_braking, document.reservationRecovery.braking},
        {report_fields::maximum_agents, document.reservationRecovery.maximumAgents},
        {report_fields::maximum_points, document.reservationRecovery.maximumPoints},
        {report_fields::maximum_steps, document.reservationRecovery.maximumSteps},
        {report_fields::goal_hold_seconds, document.reservationRecovery.goalHoldSeconds},
        {report_fields::maximum_delay_steps, document.reservationDelaySteps},
        {report_fields::delay_step_seconds, document.reservationDelayStepSeconds},
        {report_fields::recovery_attempts, runner.reservationRecoveryAttempts},
        {report_fields::recovery_successes, runner.reservationRecoverySuccesses},
        {report_fields::recovery_ms, runner.reservationRecoveryMs},
        {report_fields::recovery_seconds, runner.reservationRecoverySeconds},
        {report_fields::recovery_braking, runner.reservationRecoveryBraking},
        {report_fields::agents, nlohmann::json::array()}};
    const auto timing = reservationSettings(document);
    data[report_fields::reservations][report_fields::configured_maximum_delay_seconds] =
        timing ? nlohmann::json(static_cast<double>(timing->maximumDelaySteps)
                                * timing->delayStepSeconds)
               : nlohmann::json(nullptr);
    data[report_fields::reservations].update(reservationCbsJson(document.reservationRecovery));
    data[report_fields::reservations][report_fields::route_catalog] = reservationRouteCatalogJson(
        document.reservationRouteCatalogEnabled, document.reservationRouteCatalog);
    const auto& catalog = runner.reservationCatalog;
    data[report_fields::reservations][report_fields::catalog_result] = {
        {report_fields::status, static_cast<unsigned>(catalog.catalog.recovery.status)},
        {report_fields::selected_routes, catalog.catalog.selectedRoutes},
        {report_fields::fine_queries, catalog.fineQueries},
        {report_fields::prepared_routes, catalog.preparedRoutes},
        {report_fields::prepared_agents, catalog.preparation.preparedAgents},
        {report_fields::supplied_points, catalog.preparation.suppliedPoints},
        {report_fields::point_limited, catalog.preparation.pointLimited},
        {report_fields::preparation_bytes, catalog.peakRetainedPreparationBytes},
        {report_fields::admitted_nodes, catalog.catalog.metrics.highLevelAdmissions},
        {report_fields::expansions, catalog.catalog.metrics.expansions},
        {report_fields::conflicts, catalog.catalog.metrics.conflictWitnesses},
        {report_fields::search_bytes, catalog.catalog.metrics.peakAdmittedBytes},
        {report_fields::arrival_seconds, catalog.catalog.metrics.totalArrivalSeconds}};
    for (std::size_t i = 0; i < runner.actors().size(); ++i) {
        const auto& actor = runner.actors()[i];
        if (!actor.reservation)
            continue;
        nlohmann::json row{
            {report_fields::index, i},
            {report_fields::radius, actor.reservation->radius},
            {report_fields::offset, pointJson(actor.reservation->centerOffset)},
            {report_fields::status, static_cast<unsigned>(actor.reservationResult.status)},
            {report_fields::other_agent, actor.reservationResult.otherAgent},
            {report_fields::conflict_seconds, actor.reservationResult.seconds},
            {report_fields::points, nlohmann::json::array()}};
        for (const auto& point : actor.reservedPoints)
            row[report_fields::points].push_back(
                {{report_fields::position, pointJson(point.position)},
                 {report_fields::seconds, point.seconds}});
        data[report_fields::reservations][report_fields::agents].push_back(std::move(row));
    }
    data[report_fields::traffic] = {{report_fields::enabled, document.trafficEnabled},
                                    {report_fields::group_routing, document.groupTraffic},
                                    {report_fields::group_forecast_time_step, Runner::timeStep},
                                    {report_fields::collections, runner.trafficCollections},
                                    {report_fields::observations, nlohmann::json::array()}};
    for (const auto& row : runner.trafficObservations())
        data[report_fields::traffic][report_fields::observations].push_back(
            {{report_fields::id, row.id},
             {report_fields::min, pointJson(row.bounds.min)},
             {report_fields::max, pointJson(row.bounds.max)},
             {report_fields::pressure, row.pressure},
             {report_fields::seconds, row.seconds}});
    if (includeGeometry) {
        data[report_fields::inspections] = nlohmann::json::array();
        for (const auto* snapshot : runner.inspections()) {
            nlohmann::json capture{{report_fields::status, snapshot->status},
                                   {report_fields::domain, snapshot->domain.value()},
                                   {report_fields::source, snapshot->source},
                                   {report_fields::revision, snapshot->revision},
                                   {report_fields::reference_frame, snapshot->referenceFrame},
                                   {report_fields::frame_revision, snapshot->frameRevision},
                                   {report_fields::supported_layers, snapshot->supported},
                                   {report_fields::available_layers, snapshot->available},
                                   {report_fields::truncated_layers, snapshot->truncated},
                                   {report_fields::work_items, snapshot->workItems},
                                   {report_fields::primitives, nlohmann::json::array()}};
            for (const auto& primitive : snapshot->primitives) {
                auto points = nlohmann::json::array();
                for (std::size_t i = 0; i < inspectionPointCount(primitive.kind); ++i)
                    points.push_back(pointJson(primitive.points[i]));
                capture[report_fields::primitives].push_back(
                    {{report_fields::kind, primitive.kind},
                     {report_fields::layer, primitive.layer},
                     {report_fields::source, primitive.source},
                     {report_fields::reference, primitive.reference},
                     {report_fields::region, primitive.region},
                     {report_fields::points, std::move(points)}});
            }
            data[report_fields::inspections].push_back(std::move(capture));
        }
        data[report_fields::source_geometry] = nlohmann::json::array();
        for (const auto& triangle : document.triangles)
            data[report_fields::source_geometry].push_back(
                {pointJson(triangle.a), pointJson(triangle.b), pointJson(triangle.c)});
    }
    std::vector<const RetainedActorRouting*> flowFields;
    if (includeGeometry)
        data[report_fields::flow_fields] = nlohmann::json::array();
    for (std::size_t i = 0; i < report.agents.size(); ++i) {
        const auto& actor = report.agents[i];
        const auto& state = runner.actors()[i];
        nlohmann::json item{
            {report_fields::index, i},
            {report_fields::name, document.actors[i].name},
            {report_fields::navigation, verdictName(actor.navigation)},
            {report_fields::body,
             actor.bodyFailed   ? "failed"
             : actor.bodyChecks ? "checked_samples"
                                : "not_checked"},
            {report_fields::body_checks, actor.bodyChecks},
            {report_fields::body_failed, actor.bodyFailed},
            // A later observed arrival cannot erase an earlier progress failure.
            {report_fields::terminal_observed,
             state.parked && state.arrived && state.velocity == Vec3{}
                 && state.acceleration == Vec3{}},
            {report_fields::distance_m, actor.distance},
            {report_fields::maximum_speed_m_s, actor.maximumSpeed},
            {report_fields::maximum_acceleration_m_s2, actor.maximumAcceleration},
            {report_fields::maximum_jerk_m_s3, actor.maximumJerk},
            {report_fields::active_s, actor.activeSeconds},
            {report_fields::reserved_braking_s, actor.reservedBrakingSeconds},
            {report_fields::slow_s, actor.slowSeconds},
            {report_fields::longest_slow_s, actor.longestSlowSeconds},
            {report_fields::slow_speed_ratio, .2},
            {report_fields::arrival_s,
             actor.arrivalSeconds ? nlohmann::json(*actor.arrivalSeconds)
                                  : nlohmann::json(nullptr)},
            {report_fields::completed_legs, state.completedLegs},
            {report_fields::completed_cycles, state.completedCycles},
            {report_fields::completed_actions,
             state.previousActions + (state.actions ? state.actions->completedActions() : 0)},
            {report_fields::query_ms, state.queryMs},
            {report_fields::traffic_routing,
             {{report_fields::decision, static_cast<unsigned>(state.trafficResult.decision)},
              {report_fields::status, static_cast<unsigned>(state.trafficResult.status)},
              {report_fields::current_seconds, state.trafficResult.currentSeconds},
              {report_fields::candidate_seconds, state.trafficResult.candidateSeconds},
              {report_fields::forecast_steps, state.trafficResult.forecastSteps},
              {report_fields::checks, state.trafficChecks},
              {report_fields::switches, state.trafficSwitches},
              {report_fields::last_check_ms, state.trafficMs}}},
            {report_fields::query_status, static_cast<int>(state.route.status)},
            {report_fields::expanded_nodes, state.route.path.expandedNodes},
            {report_fields::query_message, state.route.message},
            {report_fields::first_failure, nullptr},
            {report_fields::trail, nlohmann::json::array()}};
        item[report_fields::incremental] = {
            {report_fields::settings, document.actors[i].incremental},
            {report_fields::flow, document.actors[i].incrementalFlow},
            {report_fields::status, static_cast<unsigned>(state.retainedInfo.status)},
            {report_fields::nodes, state.retainedInfo.nodeCount},
            {report_fields::portals, state.retainedInfo.portalCount},
            {report_fields::expanded, state.retainedInfo.expandedNodes},
            {report_fields::reused, state.retainedInfo.reusedNodes},
            {report_fields::queued, state.retainedInfo.queuedNodes}};
        if (includeGeometry && state.retainedRouting && state.retainedRouting->field) {
            const auto* routing = state.retainedRouting.get();
            auto found = std::ranges::find(flowFields, routing);
            const auto index = static_cast<std::size_t>(found - flowFields.begin());
            item[report_fields::incremental][report_fields::field_index] = index;
            if (found == flowFields.end()) {
                flowFields.push_back(routing);
                const auto& field = *routing->field;
                auto cells = nlohmann::json::array();
                const auto count = std::min(field.entries.size(), document.view.maximumPrimitives);
                for (std::size_t cell = 0; cell < count; ++cell) {
                    const auto& entry = field.entries[cell];
                    cells.push_back({{report_fields::node, entry.node},
                                     {report_fields::next, entry.next},
                                     {report_fields::reachable, entry.reachable},
                                     {report_fields::cost, entry.cost},
                                     {report_fields::position, pointJson(entry.position)},
                                     {report_fields::direction, pointJson(entry.direction)}});
                }
                data[report_fields::flow_fields].push_back(
                    {{report_fields::domain, routing->provider->domain().value()},
                     {report_fields::goal, pointJson(routing->goal)},
                     {report_fields::generation, field.info.generation},
                     {report_fields::status, static_cast<unsigned>(field.info.status)},
                     {report_fields::truncated, count != field.entries.size()},
                     {report_fields::cells, std::move(cells)}});
            }
        }
        item[report_fields::effective_query] =
            state.effectiveQuery ? nlohmann::json(*state.effectiveQuery) : nlohmann::json(nullptr);
        item[report_fields::dynamics] = document.actors[i].dynamics;
        item[report_fields::motion_model] =
            state.model ? nlohmann::json(state.model->name()) : nlohmann::json(nullptr);
        item[report_fields::motion_state] =
            state.model ? dynamicsFrameJson(state.dynamics) : nlohmann::json(nullptr);
        item[report_fields::rejected_motion] = state.proposedDynamics && report.failed()
                                                   ? dynamicsFrameJson(*state.proposedDynamics)
                                                   : nlohmann::json(nullptr);
        for (const auto point : state.trail)
            item[report_fields::trail].push_back({point.x, point.y, point.z});
        const auto capabilities = runner.queryCapabilities(i);
        item[report_fields::query_capabilities] = {
            {report_fields::native_algorithms, capabilities.nativeAlgorithms},
            {report_fields::adapted_algorithms, capabilities.adaptedAlgorithms},
            {report_fields::supported_features, capabilities.supported},
            {report_fields::adapted_features, capabilities.adapted},
            {report_fields::unavailable_features, capabilities.unavailable}};
        item[report_fields::route] = nlohmann::json::array();
        if (document.arrivalPlacement.allowRestedRetarget)
            item[report_fields::rested_retargeted] = state.restedRetargeted;
        if (document.arrivalPlacement.allowStationaryGuidance) {
            item[report_fields::stationary_guided] = state.stationaryGuided;
            if (state.stationaryGuided) {
                item[report_fields::active_prediction_mode] =
                    static_cast<std::int32_t>(state.controller.predictionMode());
                const auto diagnostic = stationaryGuidanceDiagnostics(state.controller);
                item[report_fields::stationary_guidance_work] = {
                    {report_fields::retained, diagnostic.retained},
                    {report_fields::status, static_cast<unsigned>(diagnostic.status)},
                    {report_fields::broad_visits, diagnostic.work.broadVisits},
                    {report_fields::pair_checks, diagnostic.work.pairChecks},
                    {report_fields::terrain_checks, diagnostic.work.terrainChecks},
                    {report_fields::preparation_pair_limit, diagnostic.maximumPairChecks},
                    {report_fields::preparation_pair_checks, diagnostic.preparationPairChecks}};
                auto& execution = item[report_fields::stationary_guidance_path] =
                    nlohmann::json::array();
                for (const auto& point : state.controller.path().points)
                    execution.push_back(pointJson(point.position));
            }
        }
        for (const auto& point : state.route.path.points)
            item[report_fields::route].push_back(
                {point.position.x, point.position.y, point.position.z});
        item[report_fields::action_guides] = nlohmann::json::array();
        if (state.preview) {
            item[report_fields::curve_length_m] = state.preview->length;
            item[report_fields::curve_maximum_curvature_m_inv] = state.preview->maximumCurvature;
            item[report_fields::curve_bending_energy_m_inv] = state.preview->bendingEnergy;
            item[report_fields::curve_preview_truncated] = state.preview->truncated;
            if (includeGeometry) {
                item[report_fields::curves] = nlohmann::json::array();
                for (const auto& span : state.preview->spans) {
                    auto points = nlohmann::json::array();
                    for (const auto point : span)
                        points.push_back(pointJson(point));
                    item[report_fields::curves].push_back(std::move(points));
                }
            }
        }
        if (includeGeometry) {
            item[report_fields::corridor] = nlohmann::json::array();
            item[report_fields::corridor_spans] = nlohmann::json::array();
            for (const auto& span : state.route.path.topology) {
                if (!span.geometry.snapshot)
                    continue;
                const auto& snapshot = *span.geometry.snapshot;
                item[report_fields::corridor_spans].push_back(
                    {{report_fields::domain, snapshot.domain.value()},
                     {report_fields::source, snapshot.source},
                     {report_fields::revision, snapshot.revision},
                     {report_fields::reference_frame, snapshot.referenceFrame},
                     {report_fields::frame_revision, snapshot.frameRevision},
                     {report_fields::geometry,
                      snapshot.geometry == rgn::NavigationCorridorGeometry::volume ? "volume"
                                                                                   : "surface"},
                     {report_fields::first_path_point, span.firstPathPoint},
                     {report_fields::last_path_point, span.lastPathPoint},
                     {report_fields::first_triangle, item[report_fields::corridor].size()},
                     {report_fields::triangle_count, span.geometry.triangles().size()},
                     {report_fields::cell_count, span.geometry.cells().size()}});
                for (const auto& triangle : span.geometry.triangles()) {
                    const auto& vertices = span.geometry.snapshot->vertices;
                    item[report_fields::corridor].push_back({pointJson(vertices[triangle[0]]),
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
                item[report_fields::action_guides].push_back(std::move(points));
            }
        if (actor.failure) {
            const auto& failure = *actor.failure;
            item[report_fields::first_failure] = {
                {report_fields::code, failure.code.name()},
                {report_fields::explanation, failure.explanation},
                {report_fields::step, failure.step},
                {report_fields::seconds, failure.seconds},
                {report_fields::position,
                 {failure.position.x, failure.position.y, failure.position.z}},
                {report_fields::penetration_m, failure.penetration}};
        }
        if (state.arrivalSubset)
            item[report_fields::arrival_subset] = {
                {report_fields::position, pointJson(state.arrivalSubset->position)},
                {report_fields::tolerance, state.arrivalSubset->tolerance}};
        data[report_fields::agents].push_back(std::move(item));
    }
    writeJson(data, path);
}
} // namespace rgn_editor
#include <vector>

#include <rgn_editor/retained_routing.h>
