#pragma once

#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/following/navigation_path_follower.h>
#include <rgn/motion/following/navigation_progress_monitor.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/navigation_trajectory_tracker.h>
#include <rgn/navigation/configuration/navigation_defaults.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <cstddef>
#include <optional>

namespace rgn {
namespace motion_detail {
class ControllerIntentAccess;
class TrackingPreviewWorkspace;
class ControllerTrackingState;
struct ControllerPreparationAccess;
struct ControllerIntent;
} // namespace motion_detail

struct NavigationMotionSchedule;
struct NavigationMotionScheduleSettings;

/// Tracking tolerances used to convert a route into movement commands.
struct MovementControllerSettings {
    float waypointTolerance{configuration::defaults::runtime::controller::waypointTolerance};
    float lookAheadDistance{configuration::defaults::runtime::controller::lookAheadDistance};
    float slowdownDistance{configuration::defaults::runtime::controller::slowdownDistance};
    NavigationProgressMonitorSettings progress{};
    MotionPlanSettings motionPlan{};
    /// Maximum fixed steps in the short physical forecast; zero disables anticipation.
    std::size_t maximumPredictionSteps{
        configuration::defaults::runtime::controller::maximumPredictionSteps};
    /// Explicit final destination radius; zero preserves the waypoint tolerance.
    /// Does not alter intermediate waypoints, body clearance or action endpoints.
    float arrivalTolerance{configuration::defaults::runtime::controller::arrivalTolerance};
    /// Ordinary prefix policy; snapshots and prepared controllers retain this identity.
    MovementPredictionMode predictionMode{static_cast<MovementPredictionMode>(
        configuration::defaults::runtime::controller::predictionMode)};
    MovementControllerSettings& prediction(MovementPredictionMode value) noexcept {
        predictionMode = value;
        return *this;
    }
    MovementControllerSettings& arrivalRadius(float value) noexcept {
        arrivalTolerance = value;
        return *this;
    }
    [[nodiscard]] float effectiveArrivalTolerance() const noexcept {
        return arrivalTolerance > 0 ? arrivalTolerance : waypointTolerance;
    }
    /// Set the short forecast budget; zero keeps ordinary reactive tracking.
    MovementControllerSettings& predictionSteps(std::size_t value) noexcept {
        maximumPredictionSteps = value;
        return *this;
    }

    [[nodiscard]] bool valid() const noexcept;
};

/// Host-observed agent state for one controller update. Velocity and acceleration
/// are physical integrator observations, not derivatives of quantized world positions.
/// The built-in kinematic integrator separately certifies float position roundoff.
struct MovementState {
    Vec3 position{};
    Vec3 velocity{};
    Vec3 acceleration{};
    Vec3 forward{1.0F, 0.0F, 0.0F};
    Vec3 up{0.0F, 0.0F, 1.0F};
    /// Current physical observation; no contact is inferred from the position or velocity.
    NavigationSupportState support{NavigationSupportState::unknown};

    [[nodiscard]] bool valid() const noexcept;
};

/// Engine-neutral desired motion produced for the host integration layer.
struct MovementCommand {
    Vec3 desiredDirection{};
    Vec3 desiredVelocity{};
    Vec3 desiredAcceleration{};
    Vec3 desiredJerk{};
    Vec3 desiredForward{};
    Vec3 desiredUp{};
    Vec3 target{};
    float desiredSpeed{};
    float remainingDistance{};
    std::size_t pathPointIndex{};
    bool reachedPathEnd{};
    bool valid{};
};

/// Stateful route/trajectory tracker that emits bounded kinematic commands.
class MovementController final {
public:
    /// Constructs a controller for @p agent with validated tracking settings.
    explicit MovementController(NavigationAgentProfile agent = {},
                                const MovementControllerSettings& settings = {});

    /// Returns the retained ordinary-preview policy; never selects a fallback.
    [[nodiscard]] MovementPredictionMode predictionMode() const noexcept {
        return settings_.predictionMode;
    }
    [[nodiscard]] bool valid() const noexcept;
    /// Installs continuous movement only; unsplit discontinuities/portal traversals
    /// refuse transactionally. Use the route execution owner for semantic actions.
    [[nodiscard]] bool setPath(Path path);
    [[nodiscard]] bool setTrajectory(NavigationTrajectory trajectory);
    /// Installs one executable span transactionally; known invalid corridors/body mismatches
    /// are rejected. Discrete fallbacks retain and consult any available swept-segment oracle.
    /// Each emitted command certifies position + velocity * dt against retained support,
    /// including acceleration/jerk filtering. Host avoidance/contact can change that step
    /// and must independently validate the displacement it actually applies.
    /// Route leaves before an action/provider boundary use finalDestination=false.
    [[nodiscard]] bool setMotionPlan(MotionPlan plan, bool finalDestination = true);
    [[nodiscard]] const MotionPlan* motionPlan() const noexcept {
        return motionPlan_ ? &*motionPlan_ : nullptr;
    }
    [[nodiscard]] NavigationTrajectoryBuildStatus retargetTrajectory(const Volume& volume,
                                                                     Vec3 destination);
    [[nodiscard]] NavigationTrajectoryTrackingStatus
    maintainTrajectory(const Volume& volume, Vec3 agentPosition, Vec3 targetPosition);
    void clear() noexcept;
    [[nodiscard]] bool hasPath() const noexcept {
        return follower_.hasPath();
    }
    [[nodiscard]] bool hasTrajectory() const noexcept {
        return trajectory() != nullptr;
    }
    [[nodiscard]] const NavigationTrajectory* trajectory() const noexcept {
        if (motionPlan_)
            return motionPlan_->trajectory();
        return trajectory_ && trajectory_->valid() ? &*trajectory_ : nullptr;
    }
    [[nodiscard]] const Path& path() const noexcept {
        return follower_.path();
    }
    [[nodiscard]] const NavigationAgentProfile& agent() const noexcept {
        return agent_;
    }
    /// Certified-curve arrival requires both endpoint proximity and ordered arc progress.
    /// Geometric progress uses continuous projection for every arrival policy; the final
    /// acceptance radius does not select a different tracking or anticipation algorithm.
    /// Proximity alone cannot consume a loop or a returning span's untraversed prefix.
    /// Projection keeps the first forward local branch, including fitted-span boundaries.
    /// Look-ahead remains an upper bound. A target returning into the current branch's
    /// interior uses its forward branch endpoint instead; a continuation projecting into
    /// that branch's terminal arc neighbourhood retains its reach (waypoint tolerance).
    /// Final arrival tolerance and retained-support visibility stay independent.
    /// After shortening, arc progress is bounded by the new length; endpoint distance
    /// keeps steering active until the host observation satisfies arrival tolerance.
    /// For plans with retained support, forecast the certified candidate followed by the configured
    /// continuation, up to maximumPredictionSteps total at this deltaTime, without advancing
    /// live progress. Tracking preserves the reactive continuation; brakingPrefix checks a finite
    /// support-braking continuation for nominal and recovery candidates. The chosen identity
    /// stays fixed for this controller; no implicit mode selection or horizon increase occurs.
    /// A predicted refusal enables the existing curvature anticipation before ordinary certified
    /// braking recovery. The coasting chord alone does not bound the tracker through later turns.
    /// Fitted and discrete plans share this finite preview. Curvature anticipation applies only
    /// to fitted plans; a refused discrete prefix proceeds to certified braking recovery.
    /// Zero prediction and caller-selected braking keep reactive behavior; the horizon is
    /// unchanged. Horizon exhaustion is not a complete stopping certificate or a guarantee of
    /// future progress. The preview does not simulate host avoidance, contacts or traversal
    /// actions, nor refund cooperative checks or host callback effects. Arrival still requires
    /// ordered arc progress. If tracking cannot produce a physical step, try certified braking
    /// without consuming rejected tracking state or declaring arrival. A missing visible target
    /// cannot suppress braking/holding inside retained support. The progress monitor stays active;
    /// unsafe braking/holding is still refused and the caller's persistent braking mode is
    /// preserved.
    [[nodiscard]] MovementCommand update(const MovementState& state, float deltaTime);
    /// Brake to rest under the ordinary acceleration/jerk and retained terrain constraints.
    /// Keeps route cursors and never reports destination arrival. Resuming retains the route;
    /// callers must admit the changed motion in their reservation table before applying it.
    MovementController& braking(bool value) noexcept {
        if (braking_ != value)
            progressMonitor_.reset();
        braking_ = value;
        return *this;
    }
    [[nodiscard]] bool isBraking() const noexcept {
        return braking_;
    }
    [[nodiscard]] NavigationProgressSnapshot progress() const noexcept {
        return progressMonitor_.snapshot();
    }

private:
    friend struct motion_detail::ControllerPreparationAccess;
    friend class motion_detail::ControllerIntentAccess;
    // Step phases share one physical/certification kernel; these are internal
    // intent states, not selectable routing algorithms or user configuration.
    enum class StepIntent {
        tracking,
        terminalBrake,
        supportBrake
    };
    [[nodiscard]] MovementCommand
    followIntent(const MovementState&, float deltaTime, bool anticipate);
    [[nodiscard]] MovementCommand supportBrakingIntent(const MovementState&, float deltaTime);
    [[nodiscard]] motion_detail::ControllerIntent
    makeIntent(const MovementState&, float deltaTime, bool anticipate, StepIntent);
    void recordIntent(const MovementState&, const MovementCommand&, float deltaTime);
    [[nodiscard]] bool
    anticipationRequired(const MovementState&, float deltaTime, bool allowDiscrete = false) const;
    [[nodiscard]] bool permitsPrediction(const MovementState&,
                                         const MovementCommand&,
                                         float deltaTime,
                                         motion_detail::TrackingPreviewWorkspace*,
                                         bool recovery = false);
    MovementCommand updateWithPreview(const MovementState&,
                                      float deltaTime,
                                      motion_detail::TrackingPreviewWorkspace*);
    MovementCommand updateStep(const MovementState& state,
                               float deltaTime,
                               bool anticipate,
                               bool terminalBraking = false);
    MovementCommand applyStep(const MovementState&, float deltaTime, bool anticipate, StepIntent);
    friend class motion_detail::ControllerTrackingState;
    friend class motion_detail::TrackingPreviewWorkspace;
    friend std::optional<MovementController> snapshotMotionController(const MovementController&);
    friend NavigationMotionSchedule buildMotionSchedule(const MovementController&,
                                                        const MovementState&,
                                                        const NavigationMotionScheduleSettings&);
    NavigationAgentProfile agent_;
    MovementControllerSettings settings_;
    NavigationPathFollower follower_;
    NavigationProgressMonitor progressMonitor_;
    std::optional<NavigationTrajectory> trajectory_;
    std::optional<MotionPlan> motionPlan_;
    float trajectoryCursor_{};
    bool braking_{};
    bool finalDestination_{true};
    NavigationTrajectoryTracker trajectoryTracker_;
};

} // namespace rgn
