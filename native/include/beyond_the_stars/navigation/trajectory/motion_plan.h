#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_domain_route.h>
#include <beyond_the_stars/navigation/trajectory/navigation_trajectory.h>

#include <cstddef>
#include <memory>
#include <optional>

namespace beyond_the_stars {

/// Policy for one continuous provider segment. Dimensions are supplied separately from the agent.
struct MotionPlanSettings {
    NavigationTrajectorySettings fitting;
    std::size_t maximumSteeringRefinements{
        configuration::defaults::trajectory::ground::maximumSteeringRefinements};
    float maximumSurfaceDeviation{
        configuration::defaults::trajectory::ground::maximumSurfaceDeviation};
    /// Bounds selected input triangles; multi-snapshot preprocessing also caps pair checks at 3x.
    std::size_t maximumCorridorTriangles{
        configuration::defaults::trajectory::ground::maximumCorridorTriangles};
    [[nodiscard]] bool valid() const noexcept;
};

/// Why a plan uses its original discrete route instead of a certified continuous curve.
enum class MotionPlanStatus {
    invalid,
    certifiedGround,
    missingCorridor,
    requiresActionSplit,
    incompatibleBody,
    invalidCorridor,
    fittingFailed,
    /// Ordered provider spans and explicit actions; inspect each segment for its certificate.
    composite,
};

/// Immutable execution plan shared by Engine, controller and UI.
/// An explicit status distinguishes certified curves from unchanged discrete fallbacks; a failed
/// fit never deletes a route or labels an off-mesh jump as a walkable curve. Domain transitions
/// remain owned by the service's action executor. Copies share both curve and corridor storage.
/// Construction performs no new path search and is bounded by fitting and corridor budgets.
class MotionPlan final {
public:
    MotionPlan() = default;
    [[nodiscard]] static MotionPlan buildGround(Path path,
                                                float agentRadius,
                                                float agentHeight,
                                                const MotionPlanSettings& settings = {});
    /// Prepares every provider span before publication. No fitting is deferred to update().
    /// A composite is not a globally certified curve: actions remain explicit and each leaf has
    /// its own status. Cancellation/deadlines are checked between bounded segment fits.
    /// Consecutive views within one provider are coalesced only after their surface union is
    /// certified. Storage seams then do not reset look-ahead or arrival braking. Physical actions
    /// and provider boundaries stay explicit; failed union fits retain the original local leaves.
    [[nodiscard]] static MotionPlan buildRoute(const MultiDomainPathResult& route,
                                               float agentRadius,
                                               float agentHeight,
                                               const MotionPlanSettings& settings = {},
                                               const QueryControl& control = {});
    [[nodiscard]] std::size_t segmentCount() const noexcept;
    /// Captures a provider-local leaf, independently owning its shared immutable payload.
    [[nodiscard]] std::optional<MotionPlan> segment(std::size_t index) const noexcept;
    /// Inclusive indices refer to path(), never to the local leaf's path.
    [[nodiscard]] std::optional<DomainSegment> segmentRange(std::size_t index) const noexcept;
    /// Transition after segment index. The final segment has no departure.
    [[nodiscard]] const TransitionTraversal* departure(std::size_t index) const noexcept;
    [[nodiscard]] MotionPlanStatus status() const noexcept;
    [[nodiscard]] const Path& path() const noexcept;
    [[nodiscard]] const NavigationTrajectory* trajectory() const noexcept;
    /// Retained support evidence, also available after a failed fit or for a one-point landing.
    /// Its presence certifies neither a curve nor the physical action that reaches this support.
    [[nodiscard]] const TrajectoryConstraint* constraint() const noexcept;
    /// Empty if fitting was never attempted (for example an incompatible body or missing corridor).
    [[nodiscard]] std::optional<NavigationTrajectoryBuildStatus> fittingStatus() const noexcept;
    /// Constraint actually submitted to fitting, retained even when fitting fails.
    /// Identifies a snapshot/policy, not necessarily a live-world revision.
    [[nodiscard]] std::optional<TrajectoryConstraintStamp> constraintStamp() const noexcept;

private:
    struct Implementation;
    std::shared_ptr<const Implementation> implementation_;
};

} // namespace beyond_the_stars
