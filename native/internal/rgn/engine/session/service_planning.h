#pragma once

#include <rgn/engine/routing/agent_route_planner.h>
#include <rgn/engine/routing/navigation_reservation_route_catalog.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/control/navigation_reserved_traffic.h>
#include <rgn/motion/control/navigation_traffic_arbitration.h>
#include <rgn/motion/control/traffic/forecast.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_transform.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_formation.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_domain_route.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/navigation_query_policy.h>
#include <rgn/planning/core/query_options.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>

namespace rgn::formation_detail {
class Alternatives;
}
namespace rgn::motion_detail {
struct RecoveryForecast;
}
namespace rgn::engine_detail {

/// Private three-phase request contract. begin/publish require the session owner's lock;
/// prepare touches only owned query data and the query-safe planner, never live agent state.
/// The owner keeps the service alive until preparation returns. Publication checks both the
/// generational agent handle and request identity, so cancellation/replacement cannot resurrect it.
/// begin stages all allocating input copies before acceptance; a preparation refusal leaves the
/// previous request intact. Errors during prepare/publish occur after acceptance, not before it.
/// prepare captures computation failures into Work without touching live state. publish commits
/// a terminal failure only if its identity is still current; cancelled/superseded work cannot
/// overwrite another request. Error-message allocation is best effort, never required to stop.
struct ServicePlanning {
    [[nodiscard]] static NavigationTrafficResult
    reconsiderTraffic(NavigationService& service,
                      NavigationAgentHandle handle,
                      const MovementState& observed,
                      const NavigationTrafficSettings& settings,
                      NavigationServiceRequestSettings query,
                      const std::shared_ptr<const NavigationQueryPolicy>& traffic,
                      const NavigationDrivenForecast* dynamics = nullptr);
    [[nodiscard]] static bool usesReservations(const NavigationService& service,
                                               NavigationAgentHandle handle);
    struct ReservationReplan {
        NavigationReservationObservation<NavigationAgentHandle> observation;
        std::optional<Vec3> destination;
        NavigationServiceRequestSettings settings;
        bool newRequest{};
        std::uint64_t previousSlot{};
        /// Optional execution subset; destination remains the caller's requested region center.
        std::optional<NavigationReservationDestination> arrival = std::nullopt;
    };
    struct ReservationAdmission {
        NavigationReservationRecovery recovery;
        bool accepted{};
    };
    /// Internal admission policy: prepare/compare without touching live controllers. accepted
    /// means the exact returned schedules have already been atomically published. Run validate
    /// after every host callback, before publication; interrupt only reads flags/clock.
    /// Strategy callbacks and spans are synchronous borrowed inputs, valid until it returns.
    /// A nonaccepted result terminates without installation or replacing its failure attribution.
    using ReservationAdmissionStrategy = std::function<ReservationAdmission(
        std::span<const NavigationReservationRecoveryAgent> current,
        std::span<const NavigationReservationRecoveryAgent> candidate,
        const std::function<PathStatus()>& validate,
        const std::function<PathStatus()>& interrupt,
        std::span<const motion_detail::TrafficForecast> currentForecasts,
        std::span<const motion_detail::TrafficForecast> candidateForecasts)>;
    [[nodiscard]] static NavigationReservedTrafficResult
    reconsiderReservations(NavigationService& service,
                           NavigationReservations& table,
                           std::span<const ReservationReplan> requests,
                           const NavigationTrafficSettings& trafficSettings,
                           const NavigationReservationRecoverySettings& recovery,
                           const std::shared_ptr<const NavigationQueryPolicy>& traffic);
    struct ReservationReplanPreparation;
    /// Prepare complete replacement routes and controllers before publishing any schedule.
    /// No begin()/publish(): those accept one request and cannot roll back a group. The owner
    /// serializes provider changes, cancellation and observations for this synchronous call.
    [[nodiscard]] static NavigationReservationRecovery
    replanReservations(NavigationService& service,
                       NavigationReservations& table,
                       std::span<const ReservationReplan> requests,
                       const NavigationReservationRecoverySettings& settings,
                       const std::function<PathStatus()>& generationCheck,
                       const ReservationAdmissionStrategy& admission = {});

    struct ReservationCatalogPreparation;
    [[nodiscard]] static NavigationReservationRouteCatalogResult
    replanReservationCatalog(NavigationService& service,
                             NavigationReservations& table,
                             std::span<const ReservationReplan> requests,
                             const NavigationReservationRecoverySettings& settings,
                             const NavigationReservationRouteCatalogSettings& catalog);

    struct ReservationReplacement;
    [[nodiscard]] static PathStatus
    prepareReservationReplacement(NavigationService& service,
                                  const ReservationReplan& request,
                                  const NavigationReservationRecoverySettings& settings,
                                  NavigationMoveRequestId requestId,
                                  ReservationReplacement& replacement);
    [[nodiscard]] static motion_detail::RecoveryForecast
    forecastReservationReplacement(ReservationReplacement& replacement,
                                   const ReservationReplan& request);
    static void installReservationReplacement(ReservationReplacement& replacement,
                                              const NavigationReservationRecoverySettings& settings,
                                              NavigationReservationConflict conflict);

    struct FormationWork {
        NavigationFormationResult placement;
        std::function<PathStatus()> generationCheck;
        std::shared_ptr<formation_detail::Alternatives> alternatives;
        QueryControl control;
        std::size_t evaluationOffset{};
    };
    [[nodiscard]] static FormationWork
    assignFormation(NavigationService& service,
                    std::span<const ReservationReplan> requests,
                    const NavigationTransform& frame,
                    const NavigationFormationSettings& formation,
                    const NavigationReservationRecoverySettings& recovery,
                    std::span<const NavigationFormationSlot> supplied,
                    std::size_t workerCount);
    struct Work {
        NavigationAgentHandle agent;
        NavigationMoveRequestId request{};
        AgentRouteQuery query;
        MotionPlanSettings motionSettings;
        bool noLocomotion{};
        std::shared_ptr<std::atomic_bool> cancellation;
        MultiDomainPathResult route;
        std::optional<MotionPlan> plan;
    };

    /// Prepare a candidate without accepting or resetting the live request. The caller owns the
    /// session lock and decides whether a complete transaction may publish this candidate.
    [[nodiscard]] static Work prepareGoal(NavigationService& service,
                                          NavigationAgentHandle handle,
                                          Vec3 start,
                                          Vec3 destination,
                                          const NavigationServiceRequestSettings& settings);

    static std::optional<Work> begin(NavigationService& service,
                                     NavigationAgentHandle agent,
                                     Vec3 start,
                                     Vec3 destination,
                                     NavigationServiceRequestSettings settings);
    static void prepare(NavigationService& service, Work& work);
    static bool publish(NavigationService& service, Work work);
    /// Observation-only recovery permission. A terminal refusal/interruption needs a new
    /// explicit request; stale-source failure retains the existing automatic recovery policy.
    /// This pure value contract does not grant work, mutate intent or query the planner.
    [[nodiscard]] static constexpr bool requiresExplicitRequest(NavigationServiceState state,
                                                                PathStatus status) noexcept {
        return state == NavigationServiceState::cancelled
               || (state == NavigationServiceState::failed && status != PathStatus::staleVolume);
    }
    /// Examines a recoverable published source path under the request lock, without copying it.
    /// Caller holds the session owner lock. Conservative segment AABBs preserve invalidation
    /// semantics; terminal historical routes cannot authorize recovery. No pointer escapes.
    static bool recoverableRouteIntersects(const NavigationService& service,
                                           NavigationAgentHandle agent,
                                           const Aabb& bounds);
};

} // namespace rgn::engine_detail
