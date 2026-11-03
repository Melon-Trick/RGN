#pragma once
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/avoidance/local_avoidance.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/following/navigation_progress_monitor.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <memory_resource>
#include <optional>
#include <string>
#include <vector>

#include <rgn_editor/action_session.h>
#include <rgn_editor/actors/definition.h>
#include <rgn_editor/motion_preview.h>
#include <rgn_editor/retained_routing.h>

namespace rgn::motion_detail {
struct MotionForecast;
enum class MotionForecastLimit;
} // namespace rgn::motion_detail
namespace rgn_editor {
struct ActorState {
    std::shared_ptr<RetainedActorRouting> retainedRouting;
    rgn::NavigationIncrementalInfo retainedInfo;
    std::uint64_t formationSlot{};
    rgn::NavigationTrafficResult trafficResult;
    double nextTrafficCheck{}, lastTrafficSwitch{-std::numeric_limits<double>::infinity()};
    double trafficMs{};
    std::size_t trafficChecks{}, trafficSwitches{};
    std::optional<rgn::NavigationReservationExecution> reservation;
    std::vector<rgn::NavigationTimedPoint> reservedPoints;
    rgn::NavigationReservationConflict reservationResult;
    double actionReservationStart{};
    std::shared_ptr<const rgn::GroundNavigationProvider> groundProvider;
    std::unique_ptr<ActionSession> actions;
    std::optional<Vec3> actionPosition;
    /// Complete authored command result, from an action or an owned reserved
    /// continuation. Physical observations remain separate until frame commit.
    std::optional<rgn::MovementState> proposedMotion;
    /// Committed diagnostic of an independent execution owner. The local
    /// controller remains a planning/support source; never advance both owners.
    std::optional<rgn::NavigationProgressSnapshot> executionProgress;
    std::optional<rgn::MotionPlan> actionSupport;
    bool landed{};
    rgn::NavigationSupportState physicalSupport{rgn::NavigationSupportState::unknown};
    std::shared_ptr<const rgn::INavigationMotionModel> model;
    DynamicsFrame dynamics;
    std::optional<DynamicsFrame> proposedDynamics;
    std::string planningFailure;
    rgn::AgentId avoidanceId{};
    /// Query result while planning; afterwards an observation for reports/rendering/timeline.
    /// Its points, topology and diagnostics remain the raw query, not corrected execution points.
    /// Corridor samples remain in the independent execution owner (plan/action session).
    rgn::PathResult route;
    /// Execution subset only; targets and public controller settings remain the user request.
    std::optional<rgn::NavigationArrivalSubset> arrivalSubset;
    std::optional<rgn::QueryPathPolicy> effectiveQuery;
    std::shared_ptr<const MotionPreview> preview;
    // Cold ownership extension: n actors retain O(n) pointers, while only p replaced
    // controllers allocate O(p + I) lease/identifier payload (I copied identifiers).
    // Avoid embedding a full optional reservation in every actor. Each replacement
    // pays one extra, admitted lease allocation; allocator metadata/reclamation costs
    // remain separate. Declaration order releases the controller before its lease.
    std::unique_ptr<rgn::RetainedMemoryBudget::Reservation> endpointControllerStorage;
    rgn::MovementController controller;
    Vec3 position{}, velocity{}, acceleration{}, preferred{};
    rgn::MovementCommand movement;
    Vec3 avoidanceOffset{};
    std::vector<Vec3> trail;
    std::vector<Vec3> targets;
    std::size_t targetIndex{}, completedLegs{}, completedCycles{};
    std::size_t previousActions{};
    float waitRemaining{};
    bool runnable{}, arrived{}, parked{}, restedRetargeted{}, stationaryGuided{};
    std::string status;
    double queryMs{};
    std::uint64_t routeRevision{};
    /// Call after all raw-query consumers and successful motion/action preparation. Future
    /// planning must query its routing owner again, never reuse this observation as input.
    void finishRouteObservation() noexcept {
        // For C raw corridor samples, discard their redundant owning array after the complete
        // query has already built its independent motion/action plan. Reports, rendering and
        // timeline consume raw points/topology, which remain intact; corrected plan points
        // must not replace those observations. Retained payload decreases by the old capacity
        // times sizeof(NavigationPathCorridorSample), without pinning an old curve or support.
        // Swap bookkeeping and auxiliary storage are O(1), with no allocation/callback. Element
        // reclamation has an O(C) upper bound and allocator deallocation has its own cost.
        // This reduces a storage coefficient, not route-query/fitting complexity or its scratch;
        // the admission ledger still charges every actually retained path component.
        decltype(route.path.corridor){}.swap(route.path.corridor);
    }
    [[nodiscard]] rgn::NavigationMotionSchedule
    reservationSchedule(const ActorDefinition& definition,
                        const rgn::NavigationMotionScheduleSettings& settings,
                        std::string* diagnostic = nullptr,
                        std::vector<rgn::TrajectoryConstraintStamp>* stamps = nullptr,
                        const rgn::QueryControl& execution = {}) const;
    [[nodiscard]] bool reservationCanWait(const ActorDefinition& definition) const;
    /// Private catalogue storage adapter; physical prediction remains native.
    [[nodiscard]] rgn::motion_detail::MotionForecast
    reservationForecast(const ActorDefinition& definition,
                        const rgn::NavigationMotionScheduleSettings& settings,
                        std::pmr::memory_resource* memory,
                        const rgn::QueryControl& execution,
                        rgn::motion_detail::MotionForecastLimit* limit = nullptr) const;
    /// Progress diagnostics follow the selected execution region, while targets retain intent.
    [[nodiscard]] Vec3 executionGoal() const {
        return arrivalSubset ? arrivalSubset->position
                             : (targets.empty() ? position : targets.at(targetIndex));
    }
    [[nodiscard]] rgn::NavigationProgressSnapshot movementProgress() const noexcept {
        return executionProgress.value_or(controller.progress());
    }
    /// Full committed host observation, including orientation/support before a
    /// reservation or model is installed. Never reads staged proposals or infers
    /// contact; preparation and bound execution use the same physical source.
    [[nodiscard]] rgn::MovementState physicalMovementObservation() const noexcept {
        return {position,
                velocity,
                acceleration,
                dynamics.motion.state.transform.forward,
                dynamics.motion.state.transform.up,
                physicalSupport};
    }
    [[nodiscard]] rgn::MovementState observedMovement() const {
        if (model || reservation)
            return physicalMovementObservation();
        return {position, velocity, acceleration};
    }
    [[nodiscard]] rgn::NavigationDrivenForecast
    drivenForecast(const ActorDefinition& definition) const {
        rgn::NavigationDrivenForecast result;
        result.model = model;
        result.settings.actuators(definition.dynamics.driver)
            .medium(definition.dynamics.environment)
            .parking();
        result.observed.motion = dynamics.motion;
        result.observed.control = dynamics.control;
        result.observed.observedAcceleration = acceleration;
        result.observed.support = physicalSupport;
        return result;
    }
};
} // namespace rgn_editor
