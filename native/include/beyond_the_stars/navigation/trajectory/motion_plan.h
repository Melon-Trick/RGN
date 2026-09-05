#pragma once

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
};

/// Immutable execution plan for the ACTIVE provider segment, shared by Engine, controller and UI.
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
    [[nodiscard]] MotionPlanStatus status() const noexcept;
    [[nodiscard]] const Path& path() const noexcept;
    [[nodiscard]] const NavigationTrajectory* trajectory() const noexcept;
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
