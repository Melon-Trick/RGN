#pragma once

#include <rgn/navigation/configuration/navigation_defaults.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <cstddef>
#include <memory>

namespace rgn {
namespace motion_detail {
class ControllerTrackingState;
class PathTrackingProducer;
struct TrackingIntent;
} // namespace motion_detail

class TrajectoryConstraint;

/// Kinematic limits and waypoint tolerances for discrete path following.
struct NavigationPathFollowerSettings {
    float waypointTolerance{configuration::defaults::runtime::controller::waypointTolerance};
    float lookAheadDistance{configuration::defaults::runtime::controller::lookAheadDistance};
    float maximumSpeed{configuration::defaults::runtime::agent::maximumSpeed};
    float maximumAcceleration{configuration::defaults::runtime::agent::maximumAcceleration};
    float slowdownDistance{configuration::defaults::runtime::controller::slowdownDistance};
    /// Final destination radius only. Accepts a remaining ordered tail within
    /// this radius, never a longer returning prefix. Zero preserves waypoint tolerance.
    float arrivalTolerance{configuration::defaults::runtime::controller::arrivalTolerance};

    [[nodiscard]] bool valid() const noexcept;
};

/// Engine-neutral velocity and facing target for one follow step.
struct NavigationDesiredMotion {
    Vec3 velocity{};
    Vec3 direction{};
    Vec3 facingDirection{};
    Vec3 acceleration{};
    Vec3 target{};
    float speed{};
    /// Selected route/curvature limit before acceleration filtering.
    float speedLimit{};
    float remainingDistance{};
    std::size_t pathPointIndex{};
    bool reachedPathEnd{};
    bool hasFacingDirection{};
    bool valid{};
};

/// Stateful look-ahead follower for a discrete Path.
class NavigationPathFollower final {
public:
    /// Constructs an empty follower with owned settings.
    explicit NavigationPathFollower(NavigationPathFollowerSettings settings = {});

    /// Installs a continuous path. Provider-local discontinuities and portal
    /// traversals require route composition and are rejected without changing
    /// the current source or cursor; this follower never executes their actions.
    [[nodiscard]] bool setPath(Path path);
    /// Retains an immutable source without copying its arrays. The source must remain immutable
    /// through every alias. Validation and length preparation are O(point count), with O(1)
    /// private storage and no allocation; cursor/state never belongs to the shared source.
    /// Non-finite segment lengths or a total not representable as float are rejected.
    /// Semantic boundaries are rejected as in setPath. Failure preserves the current
    /// source and cursor. clear() releases the shared owner.
    [[nodiscard]] bool setSharedPath(std::shared_ptr<const Path> path);
    void clear() noexcept;
    [[nodiscard]] bool hasPath() const noexcept {
        return !path().points.empty();
    }
    [[nodiscard]] const Path& path() const noexcept {
        return sharedPath_ ? *sharedPath_ : path_;
    }
    [[nodiscard]] std::size_t cursor() const noexcept {
        return cursor_;
    }
    [[nodiscard]] const NavigationPathFollowerSettings& settings() const noexcept {
        return settings_;
    }

    /// Optional support oracle restricts the observed body and each look-ahead shortcut. A blocked
    /// target is retried at half its distance along the path, up to maximumSteeringRefinements.
    /// Failure emits invalid motion, never an unchecked shortcut. Clearance is extra baked Ground
    /// inset or full provider-body radius. The borrowed oracle need only outlive this call.
    /// A nearby corner is retained until a later waypoint is visible. Its same-space
    /// exterior corner continuation may propose a supported target beyond the corner,
    /// bounded by waypointTolerance and remaining look-ahead. It uses the existing
    /// refinement allowance, preserving the original corner as its final probe.
    /// Only a subsequent host observation can consume the corner; no future body
    /// motion, reservation or arrival is authorized by this geometric proposal.
    /// Serialize calls; support callbacks must not replace/reenter this follower.
    /// Rounded edge
    /// samples may be skipped within the look-ahead distance/refinement budget.
    /// After displacement, samples follow the active leg from its projection in
    /// the same volume/frame. The connector consumes the look-ahead allowance
    /// before ordered preview. Its certified origin may reconnect as the final
    /// refinement, without rewinding or adding oracle queries.
    /// Look-ahead is an upper bound. Ordered preview stops before folding behind
    /// the active route direction; this does not consume the intervening prefix.
    [[nodiscard]] NavigationDesiredMotion
    follow(Vec3 position,
           Vec3 currentVelocity,
           float deltaTime,
           const TrajectoryConstraint* constraint = nullptr,
           float clearanceRadius = 0.0F,
           std::size_t maximumSteeringRefinements =
               configuration::defaults::trajectory::ground::maximumSteeringRefinements,
           bool finalDestination = true);
    [[nodiscard]] float remainingDistance(Vec3 position) const noexcept;

private:
    friend class motion_detail::ControllerTrackingState;
    friend class motion_detail::PathTrackingProducer;
    /// Same geometric kernel for both projections. Only the owning controller
    /// producer requests private approach metadata; public follow() discards it.
    [[nodiscard]] motion_detail::TrackingIntent
    prepareTracking(Vec3 position,
                    Vec3 currentVelocity,
                    float deltaTime,
                    const TrajectoryConstraint* constraint,
                    float clearanceRadius,
                    std::size_t maximumSteeringRefinements,
                    bool finalDestination,
                    bool captureApproach);
    bool preparePath(const Path& path);
    NavigationPathFollowerSettings settings_;
    Path path_;
    std::shared_ptr<const Path> sharedPath_;
    // Monotonic cursor: retain the suffix sum, not one distance per waypoint. Compensation
    // preserves short remaining edges when very large consumed lengths are subtracted.
    double suffixDistance_{};
    double suffixCorrection_{};
    std::size_t cursor_{};
    // Private producer hint: a support-retained bend can still be ahead of the
    // body after proximity advances cursor_. Zero denotes no retained approach;
    // the first knot has no incoming leg. This is never a support certificate.
    std::size_t approachCorner_{};
};

} // namespace rgn
