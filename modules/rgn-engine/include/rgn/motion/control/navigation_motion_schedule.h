#pragma once

#include <rgn/motion/control/movement_controller.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>

namespace rgn {
struct QueryControl;
struct NavigationMotionScheduleSettings {
    double startSeconds{};
    float timeStep{configuration::defaults::runtime::motionSchedule::timeStep};
    std::size_t maximumSteps{configuration::defaults::runtime::motionSchedule::maximumSteps};
    double goalHoldSeconds{configuration::defaults::runtime::motionSchedule::goalHoldSeconds};
    Vec3 centerOffset{};
    bool braking{configuration::defaults::runtime::motionSchedule::braking};

    NavigationMotionScheduleSettings& brake(bool value = true) noexcept {
        braking = value;
        return *this;
    }

    NavigationMotionScheduleSettings& start(double value) noexcept {
        startSeconds = value;
        return *this;
    }
    NavigationMotionScheduleSettings& step(float value) noexcept {
        timeStep = value;
        return *this;
    }
    NavigationMotionScheduleSettings& steps(std::size_t value) noexcept {
        maximumSteps = value;
        return *this;
    }
    /// Zero omits dwell for explicit composition; it does not authorize an unoccupied goal.
    NavigationMotionScheduleSettings& hold(double value) noexcept {
        goalHoldSeconds = value;
        return *this;
    }
    NavigationMotionScheduleSettings& offset(Vec3 value) noexcept {
        centerOffset = value;
        return *this;
    }
    [[nodiscard]] bool valid() const noexcept;
};
struct NavigationMotionSchedule {
    PathStatus status{PathStatus::invalidRequest};
    std::vector<NavigationTimedPoint> points;
    MovementState terminal;
    std::size_t steps{};
};
/// Isolated continuous-plan controller with the same cursor, progress and braking state.
/// Returns no value for controllers without one retained continuous MotionPlan. Shared support
/// constraints must be immutable or thread-safe when the snapshot is used on another thread.
/// The admitted path stays immutable through every alias. Capture shares its geometry without
/// revalidating/resumming points; owned configuration identifiers and mutable tracking state
/// remain independent. Route replacement/clear on either controller does not clear the other.
[[nodiscard]] std::optional<MovementController>
snapshotMotionController(const MovementController& source);

/// Preview the actual controller at a fixed simulation step, including braking to rest.
/// The copy preserves the live controller's cursor and progress. Never publishes a partial
/// schedule on failure. settings.braking selects stopping instead of following, independently
/// of source mode. Terrain checks use the retained MotionPlan; the host must invalidate/rebuild
/// after terrain changes and check its actual executed displacement.
/// This does not simulate an arbitrary external physics or action executor.
[[nodiscard]] NavigationMotionSchedule
buildMotionSchedule(const MovementController& source,
                    const MovementState& initial,
                    const NavigationMotionScheduleSettings& settings = {});
/// Same isolated rollout with cooperative cancellation/deadline checks at each physical step.
[[nodiscard]] NavigationMotionSchedule
buildMotionSchedule(const MovementController& source,
                    const MovementState& initial,
                    const NavigationMotionScheduleSettings& settings,
                    const QueryControl& execution);
} // namespace rgn
