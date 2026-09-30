#pragma once
#include <beyond_the_stars/motion/avoidance/local_avoidance.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <bts_editor/action_session.h>
#include <bts_editor/actors/definition.h>
#include <bts_editor/motion_preview.h>
#include <bts_editor/retained_routing.h>

namespace bts_editor {
struct ActorState {
    std::shared_ptr<RetainedActorRouting> retainedRouting;
    beyond_the_stars::NavigationIncrementalInfo retainedInfo;
    std::uint64_t formationSlot{};
    beyond_the_stars::NavigationTrafficResult trafficResult;
    double nextTrafficCheck{}, lastTrafficSwitch{-std::numeric_limits<double>::infinity()};
    double trafficMs{};
    std::size_t trafficChecks{}, trafficSwitches{};
    std::optional<beyond_the_stars::NavigationReservationExecution> reservation;
    std::vector<beyond_the_stars::NavigationTimedPoint> reservedPoints;
    beyond_the_stars::NavigationReservationConflict reservationResult;
    double actionReservationStart{};
    std::shared_ptr<const beyond_the_stars::GroundNavigationProvider> groundProvider;
    std::unique_ptr<ActionSession> actions;
    std::optional<Vec3> actionPosition;
    std::optional<beyond_the_stars::MovementState> actionState;
    std::optional<beyond_the_stars::MotionPlan> actionSupport;
    bool landed{};
    beyond_the_stars::NavigationSupportState physicalSupport{
        beyond_the_stars::NavigationSupportState::unknown};
    std::shared_ptr<const beyond_the_stars::INavigationMotionModel> model;
    DynamicsFrame dynamics;
    std::optional<DynamicsFrame> proposedDynamics;
    std::string planningFailure;
    beyond_the_stars::AgentId avoidanceId{};
    beyond_the_stars::PathResult route;
    std::optional<beyond_the_stars::QueryPathPolicy> effectiveQuery;
    std::shared_ptr<const MotionPreview> preview;
    beyond_the_stars::MovementController controller;
    Vec3 position{}, velocity{}, acceleration{}, preferred{};
    beyond_the_stars::MovementCommand movement;
    Vec3 avoidanceOffset{};
    std::vector<Vec3> trail;
    std::vector<Vec3> targets;
    std::size_t targetIndex{}, completedLegs{}, completedCycles{};
    std::size_t previousActions{};
    float waitRemaining{};
    bool runnable{}, arrived{}, parked{};
    std::string status;
    double queryMs{};
    std::uint64_t routeRevision{};
    [[nodiscard]] beyond_the_stars::NavigationMotionSchedule
    reservationSchedule(const ActorDefinition& definition,
                        const beyond_the_stars::NavigationMotionScheduleSettings& settings,
                        std::string* diagnostic = nullptr,
                        std::vector<beyond_the_stars::TrajectoryConstraintStamp>* stamps = nullptr,
                        const beyond_the_stars::QueryControl& execution = {}) const;
    [[nodiscard]] bool reservationCanWait(const ActorDefinition& definition) const;
    [[nodiscard]] beyond_the_stars::MovementState observedMovement() const {
        beyond_the_stars::MovementState state{position, velocity, acceleration};
        if (model || reservation) {
            state.forward = dynamics.motion.state.transform.forward;
            state.up = dynamics.motion.state.transform.up;
            state.support = physicalSupport;
        }
        return state;
    }
    [[nodiscard]] beyond_the_stars::NavigationDrivenForecast
    drivenForecast(const ActorDefinition& definition) const {
        beyond_the_stars::NavigationDrivenForecast result;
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
} // namespace bts_editor
