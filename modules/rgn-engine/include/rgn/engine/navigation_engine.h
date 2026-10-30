#pragma once

#include <rgn/engine/configuration/navigation_agent_setup.h>
#include <rgn/engine/configuration/navigation_ground_setup.h>
#include <rgn/engine/configuration/navigation_link_setup.h>
#include <rgn/engine/configuration/navigation_surface_setup.h>
#include <rgn/engine/configuration/navigation_volume_setup.h>
#include <rgn/engine/navigation_engine_runtime.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/navigation_playback.h>
#include <rgn/engine/routing/navigation_reservation_route_catalog.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/control/driven_motion_setup.h>

#include <functional>
#if defined(RGN_HAS_GROUND)
    #include <rgn/engine/streaming/ground/ground_navigation_stream.h>
#endif
#include <rgn/engine/diagnostics/navigation_diagnostics.h>
#include <rgn/engine/navigation_formation_execution.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/control/navigation_reserved_traffic.h>
#include <rgn/navigation/surface/surface_navigation_provider.h>
#include <rgn/planning/core/i_navigation_provider.h>
#include <rgn/world/volume/volume_build_settings.h>

#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace rgn {
class TrajectoryConstraint;
class NavigationCongestion;

class GeometryProvider;
class Volume;

/// High-level composition root for the common build -> agent -> navigate -> update workflow.
///
/// NavigationEngine owns region and agent lifetimes, hides provider identifiers and supplies safe
/// product defaults. It is the recommended application boundary. NavigationService and individual
/// providers remain available as specialized APIs for integrations requiring complete policy
/// control. Like NavigationService, mutate and update one engine from a single gameplay thread.
///
/// @par Strategy and lifecycle
/// The Engine is the product composition root: it owns providers, agents, async jobs, cache
/// invalidation and atomic route publication. Hosts provide geometry/physics and consume frames;
/// they do not reinterpret path topology or implement generic smoothing/progress algorithms.
///
/// @par Resource and failure policy
/// NavigationEngineSettings bounds queues, caches and diagnostics. Existing valid routes remain
/// usable while replacement data is prepared; cancellation or build failure cannot expose a
/// half-published region. Const provider queries may run on workers, while mutation/publication is
/// serialized by the owning gameplay thread.
class NavigationEngine final {
public:
    /// Compiled-in backend declarations, independent of any live region or body.
    [[nodiscard]] static std::optional<QueryCapabilities>
    builtinQueryCapabilities(NavDomain domain) noexcept;
    /// Captures the selected region through its provider's common inspection contract.
    [[nodiscard]] std::optional<NavigationInspection>
    inspect(NavigationRegionHandle region, const InspectionSettings& settings = {}) const;
    [[nodiscard]] std::optional<QueryCapabilities>
    queryCapabilities(NavigationRegionHandle region) const;
    explicit NavigationEngine(NavigationEngineSettings settings = {});
    ~NavigationEngine();
    NavigationEngine(const NavigationEngine&) = delete;
    NavigationEngine& operator=(const NavigationEngine&) = delete;
    NavigationEngine(NavigationEngine&&) noexcept;
    NavigationEngine& operator=(NavigationEngine&&) noexcept;

    [[nodiscard]] bool valid() const noexcept;

    /// Retain a world-scoped observation source; nullptr detaches it. Requires initialization
    /// through advance(). Each future synchronous/asynchronous request captures fresh costs,
    /// composed after its custom policy. Existing routes and queued work are not replanned.
    /// Hosts supply observations and advance the clock/world stamp on authoritative mutations.
    /// This changes routing costs only: it neither reserves space nor replaces local avoidance.
    [[nodiscard]] bool setCongestion(std::shared_ptr<const NavigationCongestion> congestion);
    /// Publish one complete traffic frame from the last accepted positions of live agents, then
    /// attach that source. Call once after observing all agents, using absolute simulation time.
    /// Unobserved/destroyed agents are absent. Each influence box is centred on the navigation
    /// anchor, with radius + padding on every axis; pressure is added cost per world unit/body.
    /// This is a routing influence, not a collision body or a reservation. Refusal is atomic.
    [[nodiscard]] bool collectCongestion(std::shared_ptr<NavigationCongestion> congestion,
                                         TrajectoryConstraintStamp stamp,
                                         double seconds,
                                         float padding = 0,
                                         float pressure = 1);

    /// Configure locally, then validate/publish once. A throwing callback publishes nothing here.
    /// Callbacks must not mutate this engine themselves and must not retain setup references.
    [[nodiscard]] std::optional<NavigationEngineAgentHandle>
    agent(const std::function<void(NavigationAgentSetup&)>& configure = {});
    [[nodiscard]] NavigationRegionResult
    volume(const GeometryProvider& geometry,
           Aabb bounds,
           const std::function<void(NavigationVolumeSetup&)>& configure = {});
    [[nodiscard]] NavigationRegionResult
    surface(const GeometryProvider& geometry,
            const std::function<void(NavigationSurfaceSetup&)>& configure = {});
#if defined(RGN_HAS_GROUND)
    [[nodiscard]] NavigationRegionResult
    ground(const GeometryProvider& geometry,
           Aabb bounds,
           const std::function<void(NavigationGroundSetup&)>& configure = {});
    [[nodiscard]] NavigationRegionResult
    groundStream(const GeometryProvider& geometry,
                 Aabb bounds,
                 const std::function<void(NavigationGroundSetup&)>& configure = {},
                 const GroundStreamingSettings& streaming = {});
#endif
    [[nodiscard]] std::optional<NavTransitionId>
    connect(NavigationRegionHandle from,
            NavigationRegionHandle to,
            const std::function<void(NavigationLinkSetup&)>& configure);

    /// Registers a custom backend. Ordinary integrations should use the build helpers below.
    [[nodiscard]] NavigationRegionResult
    registerProvider(std::shared_ptr<const INavigationProvider> provider);
    [[nodiscard]] NavigationRegionResult
    registerProvider(std::shared_ptr<const INavigationProvider> provider,
                     const NavigationRegionPolicy& policy);
    [[nodiscard]] NavigationRegionResult addVolume(std::shared_ptr<const Volume> volume);
    /// Voxelizes geometry into an SVO-backed volume and registers it as one engine region.
    [[nodiscard]] NavigationRegionResult buildVolume(const GeometryProvider& geometry,
                                                     Aabb bounds,
                                                     const VolumeBuildSettings& settings = {});
    [[nodiscard]] NavigationRegionResult buildSurface(const GeometryProvider& geometry,
                                                      const SurfaceBuildSettings& settings = {});
#if defined(RGN_HAS_GROUND)
    [[nodiscard]] NavigationRegionResult buildGround(const GeometryProvider& geometry,
                                                     Aabb bounds,
                                                     const NavigationGroundSettings& settings = {});
    [[nodiscard]] NavigationRegionResult
    buildGround(const GeometryProvider& geometry, Aabb bounds, const GroundBuildSettings& settings);
    /// Creates a persistent native-owned tiled Ground world from one authoritative snapshot.
    /// Already integrated obstacles are included before publication; their triangles also count
    /// toward the stream input limit. The retained host source excludes generated obstacle boxes.
    /// Captures at most maximumInputTriangles finite triangles, including those outside bounds.
    /// Capture is O(T) time and O(min(T, limit)) elements; callback providers control iteration
    /// duration. On overflow outputUpdate reports budgetExceeded and no region is published.
    /// This per-capture limit excludes host buffers, build scratch and retained navmesh data.
    [[nodiscard]] NavigationRegionResult
    buildGroundStream(const GeometryProvider& geometry,
                      Aabb bounds,
                      const GroundBuildSettings& buildSettings = {},
                      const GroundStreamingSettings& streamingSettings = {},
                      GroundStreamingUpdate* outputUpdate = nullptr);
    [[nodiscard]] NavigationRegionResult
    buildGroundStream(const GeometryProvider& geometry,
                      Aabb bounds,
                      const GroundBuildSettings& buildSettings,
                      const GroundStreamingSettings& streamingSettings,
                      const NavigationRegionPolicy& policy,
                      GroundStreamingUpdate* outputUpdate = nullptr);
    /// Builds an overlapping spatial LOD stack as independently cached persistent regions.
    /// All returned LODs retain one immutable geometry capture. Capture obeys the smallest input
    /// triangle limit among the requested levels; no region is published if capture exceeds it.
    /// Already integrated obstacles are captured in each level's build and input triangle limit.
    /// Every level is prepared before one graph/handle publication. A failed level or publication
    /// leaves existing regions unchanged and returns a typed failure, including allocation refusal.
    /// No rollback requires another graph publication. Diagnostics retain the failed phase/level.
    [[nodiscard]] NavigationGroundLodResult
    buildGroundLod(const GeometryProvider& geometry,
                   Aabb bounds,
                   std::span<const NavigationGroundLodLevel> levels);
    /// Synchronizes geometry into a persistent Ground world without replacing its region handle.
    /// Includes currently integrated obstacles in the same publication and input triangle limit.
    /// Retains the host source separately so later obstacle movement/removal leaves no baked boxes.
    /// A capture-budget rejection preserves the existing region and its source snapshot.
    [[nodiscard]] GroundStreamingUpdate
    synchronizeGroundStream(NavigationRegionHandle region,
                            const GeometryProvider& geometry,
                            Aabb bounds,
                            const GroundBuildSettings& buildSettings = {},
                            const GroundStreamingSettings& streamingSettings = {});
    /// Rebuilds one logical Ground region and publishes it without invalidating its handle.
    [[nodiscard]] NavigationRegionResult replaceGround(NavigationRegionHandle region,
                                                       const GeometryProvider& geometry,
                                                       Aabb bounds,
                                                       const GroundBuildSettings& settings);
    [[nodiscard]] std::optional<GroundDebugSnapshot>
    captureGroundDebug(NavigationRegionHandle region) const;
    [[nodiscard]] std::optional<GroundField> groundInfo(NavigationRegionHandle region) const;
    /// Polls published resolution and background refinement without waiting for its completion.
    /// Returns no value for stale handles and regions that are not persistent Ground streams.
    [[nodiscard]] std::optional<GroundStreamingState>
    groundStreamState(NavigationRegionHandle region) const;
#endif
    bool removeRegion(NavigationRegionHandle region);

    [[nodiscard]] std::optional<NavTransitionId>
    connectRegions(const NavigationConnection& connection);
    /// Validates the exact guided rail with a borrowed, synchronous swept-sphere oracle.
    /// Refuses stale providers/collision during preparation; preserves all authored metadata.
    /// The oracle is not retained: future collision changes still require host invalidation.
    [[nodiscard]] std::optional<NavTransitionId>
    connectGuidedRegions(const NavigationConnection& connection,
                         const TrajectoryConstraint& collision,
                         float agentRadius);
    bool registerTraversalAction(NavAction action, NavigationActionRegistration registration);
    bool unregisterTraversalAction(NavAction action);
    /// Overrides the action-wide registration for one registered inter-provider transition.
    bool registerTransitionHandler(NavTransitionId transition,
                                   NavigationActionRegistration registration);
    bool unregisterTransitionHandler(NavTransitionId transition);
    /// Supplies physical execution for automatically selected links within a provider domain.
    bool registerProviderLinkHandler(NavDomain domain, NavigationActionRegistration registration);
    bool unregisterProviderLinkHandler(NavDomain domain);

    [[nodiscard]] std::optional<NavigationEngineAgentHandle>
    createAgent(const NavigationAgentSettings& settings = {});
    /// Opt-in bounded synchronous reconsideration during update(). Reserved/action routes report
    /// unsupported; they require coordinated execution. Failed candidates preserve the live route.
    bool setTrafficSettings(NavigationEngineAgentHandle agent,
                            const NavigationTrafficSettings& settings);
    [[nodiscard]] std::optional<NavigationTrafficResult>
    trafficStatus(NavigationEngineAgentHandle agent) const;
    bool destroyAgent(NavigationEngineAgentHandle agent);
    /// Retain a shared goal-routing context for subsequent queries and replans. Null detaches.
    bool setRetainedRouting(NavigationEngineAgentHandle agent,
                            std::shared_ptr<NavigationDomainRoutes> routing);

    /// Stop/resume an unreserved route. An engaged action finishes before the stop.
    /// Reserved agents require recoverReservations with the braking configuration.
    bool setBraking(NavigationEngineAgentHandle agent, bool braking);

    /// Gate the ordinary controller against one reservation at the table's current time.
    /// Rejected commands publish no movement. The host must handle physical stopping/recovery;
    /// cancellation/destruction does not release reservations or certify a stopped body.
    /// Continuous movement and external action proposals are supported; noLocomotion is refused.
    bool setReservationExecution(NavigationEngineAgentHandle agent,
                                 std::optional<NavigationReservationExecution> execution);
    [[nodiscard]] std::optional<NavigationReservationConflict>
    reservationExecutionStatus(NavigationEngineAgentHandle agent) const;

    /// Prepares inputs before replacing the current request. Accepted search/fitting failures
    /// return a terminal result with its request identity; error text is optional under pressure.
    /// Pre-acceptance allocation/admission failures may throw std::bad_alloc and preserve the
    /// previous request. Destination capacity and preparation tokens share the Engine ledger.
    [[nodiscard]] NavigationStartResult
    navigate(NavigationEngineAgentHandle agent, Vec3 currentPosition, Vec3 destination);
    [[nodiscard]] NavigationStartResult navigate(NavigationEngineAgentHandle agent,
                                                 Vec3 currentPosition,
                                                 Vec3 destination,
                                                 const NavigationRequestSettings& settings);
    /// Queues planning on the Engine scheduler. Higher priority work runs first.
    /// Rejected submissions preserve the previous request, destinations and recovery settings.
    [[nodiscard]] NavigationEngineRequest
    navigateAsync(NavigationEngineAgentHandle agent,
                  Vec3 currentPosition,
                  Vec3 destination,
                  const NavigationRequestSettings& settings = {});
    /// Starts an ordered route whose waypoints are planned lazily as the agent advances.
    [[nodiscard]] NavigationStartResult
    navigateThrough(NavigationEngineAgentHandle agent,
                    Vec3 currentPosition,
                    std::span<const Vec3> destinations,
                    const NavigationRequestSettings& settings = {});
    [[nodiscard]] NavigationEngineRequest
    navigateThroughAsync(NavigationEngineAgentHandle agent,
                         Vec3 currentPosition,
                         std::span<const Vec3> destinations,
                         const NavigationRequestSettings& settings = {});
    bool appendDestination(NavigationEngineAgentHandle agent, Vec3 destination);
    /// Stops the agent and discards its remaining destinations. A new navigate call may restart it.
    bool cancel(NavigationEngineAgentHandle agent);
    /// Stops all agents and discards their destinations/requests; world maintenance stays
    /// scheduled.
    void cancelAll();

    [[nodiscard]] NavigationEngineFrame
    update(NavigationEngineAgentHandle agent, const MovementState& state, float deltaTime);
    /// Follow the ordinary agent lifecycle using the complete physical observation and model.
    /// No host body is mutated. Apply frame.driven only after host collision acceptance.
    [[nodiscard]] NavigationEngineFrame drive(NavigationEngineAgentHandle agent,
                                              const NavigationDrivenForecast& observed,
                                              float deltaTime);
    /// Same step with per-call facts, published only if the final frame is applicable.
    /// Clear receipt before validation/callbacks; waiting/refusal/exception leaves it absent.
    [[nodiscard]] NavigationEngineFrame drive(NavigationEngineAgentHandle agent,
                                              const NavigationDrivenForecast& observed,
                                              float deltaTime,
                                              std::optional<NavigationDrivenStepReceipt>& receipt);
    [[nodiscard]] NavigationEngineFrame drive(NavigationEngineAgentHandle agent,
                                              std::shared_ptr<const INavigationMotionModel> model,
                                              const NavigationDrivenState& observed,
                                              float deltaTime,
                                              const std::function<void(DrivenSetup&)>& configure) {
        return drive(agent, {std::move(model), drivenSettings(configure), observed}, deltaTime);
    }
    [[nodiscard]] NavigationDrivenSchedule
    drivenReservationTrajectory(NavigationEngineAgentHandle agent,
                                const NavigationDrivenForecast& observed,
                                const NavigationMotionScheduleSettings& settings = {}) const;
    [[nodiscard]] NavigationEngineFrame status(NavigationEngineAgentHandle agent) const;
    /// Capture external-only playback of the installed route; refuse pending replans/async work.
    /// Caller-owned snapshot memory; no live action is started and reservations are detached.
    [[nodiscard]] std::unique_ptr<NavigationPlayback>
    snapshotPlayback(NavigationEngineAgentHandle agent) const;
    /// Host-polled action. Polling does not advance timers or execute movement.
    /// Execute one pure host proposal for the current external action. Identity, occupancy and
    /// clock admission precede lifecycle advancement; rejected proposals preserve the action.
    /// Apply proposed only when movement.valid. Contact/terrain remain host responsibilities.
    /// Ordinary update() does not advance a reserved external action without this proposal.
    [[nodiscard]] NavigationEngineFrame updateAction(NavigationEngineAgentHandle agent,
                                                     NavigationActionExecutionId execution,
                                                     NavigationMoveRequestId request,
                                                     const MovementState& observed,
                                                     const MovementState& proposed,
                                                     float deltaTime);

    [[nodiscard]] std::optional<NavigationPendingAction>
    pendingAction(NavigationEngineAgentHandle agent) const;
    /// Queues success/failure; the next update validates the observed landing before resuming.
    bool completeAction(NavigationEngineAgentHandle agent,
                        NavigationActionExecutionId execution,
                        NavigationMoveRequestId request,
                        NavigationActionStatus outcome);
    [[nodiscard]] std::optional<NavigationRouteView> route(NavigationEngineAgentHandle agent) const;
    /// Complete provider route and departures. Copies retain immutable geometry after replanning.
    [[nodiscard]] std::optional<MotionPlan> motionPlan(NavigationEngineAgentHandle agent) const;
    /// Read-only fixed-step preview of the installed controller through braking to rest.
    /// Publish returned points with NavigationReservations::schedule/reserveAll, then bind
    /// execution. Actions and observation-only routes require an explicit physical executor, not a
    /// fabricated duration. Such routes are refused by this controller-only preview.
    [[nodiscard]] NavigationMotionSchedule
    reservationTrajectory(NavigationEngineAgentHandle agent,
                          const MovementState& initial,
                          const NavigationMotionScheduleSettings& settings = {}) const;
    /// Replace all supplied agents' reservations atomically from observed physical states.
    /// Retains untouched owners, rejects stale routes and preserves all schedules on failure.
    /// Does not reset momentum; callers keep the world/table clock fixed during this operation.
    /// Prepare a physically synchronized group on existing action-free routes. All agents must
    /// share the supplied reservation table and have one destination. Admission is atomic.
    [[nodiscard]] NavigationServiceMovingFormation prepareMovingFormation(
        NavigationReservations& table,
        std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
        std::span<const NavigationTransform> guide,
        const NavigationMovingFormationSettings& settings = {},
        const QueryControl& execution = {});
    /// Return exact next states for the entire group and advance its shared cursor together.
    [[nodiscard]] NavigationMovingFormationStep updateMovingFormation(
        NavigationServiceMovingFormation& formation,
        std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
        const QueryControl& execution = {});

    [[nodiscard]] NavigationReservationRecovery recoverReservations(
        NavigationReservations& table,
        std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
        const NavigationReservationRecoverySettings& settings = {});
    /// Recompute retained destinations/settings on current providers, then atomically admit
    /// routes, controllers and schedules from the observed group. A failure preserves all
    /// previous routes and reservations. Predicted external actions are supported before
    /// engagement. Running actions, noLocomotion and pending async work refuse.
    /// The table's world frame/revision must remain current; serialize world edits with calls.
    /// Native fine-route candidates per physical profile, followed by finite-catalog CBS.
    /// Every accepted replacement route/controller is installed only after group publication.
    /// Refusal preserves the active requests, destinations and reservations. Alternatives use
    /// spatial exclusion on captured continuous provider spans; this is not all-path CBS.
    [[nodiscard]] NavigationReservationRouteCatalogResult replanReservationCatalog(
        NavigationReservations& table,
        std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
        const NavigationReservationRouteCatalogSettings& catalog = {},
        const NavigationReservationRecoverySettings& recovery = {});
    [[nodiscard]] NavigationReservationRouteCatalogResult navigateReservationCatalog(
        NavigationReservations& table,
        std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
        std::span<const Vec3> destinations,
        const NavigationReservationRouteCatalogSettings& catalog = {},
        const NavigationReservationRecoverySettings& recovery = {});

    [[nodiscard]] NavigationReservationRecovery replanReservations(
        NavigationReservations& table,
        std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
        const NavigationReservationRecoverySettings& settings = {});

    /// Reconsider the complete reserved group's retained goals against one traffic capture.
    /// Compare feasible physical schedules, including waits, then publish all controllers and
    /// reservations only on a material aggregate gain. Every refusal preserves active routes.
    /// interval/cooldown use the table's simulation clock and apply to each participating agent;
    /// overlapping groups therefore cannot bypass cooldown. A new move or binding resets it.
    /// Call after observing the whole group and advancing its table clock. The traffic and
    /// recovery fixed steps must agree. Continuous kinematic movement only; synchronous.
    [[nodiscard]] NavigationReservedTrafficResult reconsiderReservations(
        NavigationReservations& table,
        std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
        const NavigationTrafficSettings& traffic = {},
        const NavigationReservationRecoverySettings& recovery = {});

    /// Start or replace the whole group's destinations, fine paths and physical schedules
    /// atomically. Destinations correspond to observations in input order; each agent keeps its
    /// profile and request policy. Queued waypoints are replaced only on success. Idle agents
    /// are accepted when already bound to this table. Refusals preserve request identities,
    /// routes, queues and reservations. The same execution limits as replanReservations apply.
    [[nodiscard]] NavigationReservationRecovery navigateReservations(
        NavigationReservations& table,
        std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
        std::span<const Vec3> destinations,
        const NavigationReservationRecoverySettings& settings = {});

    /// Match each agent to reachable targets using fine routes and physical duration, then
    /// atomically publish all goals and schedules. Shares layout and Hungarian assignment with
    /// NavigationFormation. Quotas include candidate evaluations; unsupported actions are not
    /// fabricated into motion. A refusal preserves the live group. Custom slots use world space.
    /// Independent candidate queries use up to settings.workerCount scoped consumers including
    /// this caller. All join before deterministic assignment and atomic publication. The operation
    /// remains synchronous; these consumers are separate from the Engine scheduler's queue.
    /// Observations may supply pure, thread-safe action predictors for composite routes.
    /// Engaged actions and combined driven/action execution on one agent remain unsupported.
    [[nodiscard]] NavigationFormationExecution navigateFormation(
        NavigationReservations& table,
        std::span<const NavigationReservationObservation<NavigationEngineAgentHandle>> observations,
        const NavigationTransform& frame,
        const NavigationFormationSettings& formation = {},
        const NavigationReservationRecoverySettings& recovery = {},
        std::span<const NavigationFormationSlot> slots = {});

    /// Invalidates cached queries intersecting changed world geometry and schedules affected
    /// active routes for automatic replanning from their next observed position. Reserved agents
    /// wait for replanReservations with coherent group observations instead of individual jobs.
    /// A change intersecting a registered region also cancels unpublished asynchronous queries
    /// conservatively: they have no corridor yet. Destinations are retained for the next update.
    void notifyNavigationChanged(Aabb changedBounds);
    [[nodiscard]] NavigationEngineCacheStats cacheStats() const noexcept;
    [[nodiscard]] NavigationEngineRuntimeStats runtimeStats() const noexcept;

    /// Promotes a stationary obstacle into local Ground/Volume navigation and removes it when it
    /// moves again. Ground streams rebuild only changed cached tiles.
    /// Volume occupancy and observation metadata are preserved if preparation fails. Ground
    /// rebuilding is scheduled after that commit and may fail independently. Unchanged Volume
    /// observations retain their revisions; newly registered/replaced volumes are reconciled.
    /// Failed Ground rebuilds retain dirty work for the next valid observation or invalidation.
    /// Retries coalesce while queued; success clears the pending work, with no background retry
    /// loop. Observation nodes and buckets use the shared retention budget; refusal throws
    /// bad_alloc before changing existing observations. Erasing a record releases its node; buckets
    /// remain admitted until the map frees them. Occlusion owner vectors/objects and
    /// replacement-entry scratch share this admission, including old/new overlap. Deferred nodes
    /// and voxel sets retain their charge beyond Engine destruction until cleanup releases them.
    /// Volume publication scratch remains separate. Failed mutation keeps the previous owners.
    [[nodiscard]] NavigationTemporaryObstacleState
    observeTemporaryObstacle(const NavigationTemporaryObstacleObservation& observation);
    bool removeTemporaryObstacle(NavigationTemporaryObstacleId obstacle);

    [[nodiscard]] std::size_t regionCount() const noexcept;
    [[nodiscard]] std::size_t agentCount() const noexcept;

    [[nodiscard]] NavigationTransitionGenerationReport automaticTransitionReport() const;
    [[nodiscard]] std::vector<NavigationLogRecord> diagnosticRecords() const;
    void clearDiagnostics() noexcept;

private:
    [[nodiscard]] NavigationEngineFrame
    updateImpl(NavigationEngineAgentHandle agent,
               const MovementState& state,
               float deltaTime,
               const NavigationDrivenForecast* dynamics,
               const MovementState* actionProposal = nullptr,
               NavigationActionExecutionId execution = 0,
               NavigationMoveRequestId actionRequest = 0,
               std::optional<NavigationDrivenStepReceipt>* prepared = nullptr);
    [[nodiscard]] std::optional<NavTransitionId>
    connectRegionsImpl(const NavigationConnection& connection,
                       const TrajectoryConstraint* collision,
                       float agentRadius);
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace rgn
