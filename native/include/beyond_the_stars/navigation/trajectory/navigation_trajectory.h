#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

namespace beyond_the_stars {

class Volume;
struct NavigationTrajectoryBuildResult;

/// Curve fitting, clearance and adaptive-sampling policy.
struct NavigationTrajectorySettings {
    float agentRadius{};
    float tangentScale{1.0F};
    float maximumChordLength{0.5F};
    float maximumCurveDeviation{0.025F};
    std::size_t maximumSamples{65'536};
    std::size_t maximumRepairIterations{12};

    [[nodiscard]] bool valid() const noexcept;
};

/// Position and differential properties at one arc-length location.
struct NavigationTrajectorySample {
    Vec3 position{};
    Vec3 tangent{};
    Vec3 facing{};
    float distance{};
    float normalizedDistance{};
    float curvature{};
    std::size_t segment{};

    [[nodiscard]] bool valid() const noexcept;
};

/// Outcome of continuous-trajectory construction or retargeting.
enum class NavigationTrajectoryBuildStatus {
    success,
    invalidSettings,
    invalidPath,
    noCollisionFreeCurve,
    sampleBudgetExceeded,
};

/// Immutable-topology, continuous collision-checked route representation.
///
/// The curve is parameterized by arc length. A trajectory retains its source Path and the volume
/// revision used for validation, allowing callers to reject stale motion before execution.
///
/// @par Strategy and natural-motion invariant
/// Cubic Hermite spans are adaptively sampled and collision-checked. Ordinary connected spans must
/// preserve tangent continuity and must not introduce tessellation zigzags, loops or abrupt facing
/// changes. Discontinuities belong to explicit traversal actions rather than curve fitting.
///
/// @par Resource and failure policy
/// maximumSamples and maximumRepairIterations bound memory/work. Invalid tangents are reduced
/// locally; failure returns a NavigationTrajectoryBuildStatus and never publishes a partially
/// validated curve. Samples are addressed by arc length so look-ahead is independent of mesh point
/// density. A future TrajectoryConstraint generalizes validation beyond Volume without duplicating
/// the fitting algorithm.
class NavigationTrajectory final {
public:
    NavigationTrajectory();
    ~NavigationTrajectory();
    NavigationTrajectory(NavigationTrajectory&&) noexcept;
    NavigationTrajectory& operator=(NavigationTrajectory&&) noexcept;
    NavigationTrajectory(const NavigationTrajectory&) = delete;
    NavigationTrajectory& operator=(const NavigationTrajectory&) = delete;

    [[nodiscard]] static NavigationTrajectoryBuildResult
    build(const Path& path, const Volume& volume, NavigationTrajectorySettings settings = {});

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] bool validFor(const Volume& volume) const noexcept;
    [[nodiscard]] float length() const noexcept;
    [[nodiscard]] std::size_t segmentCount() const noexcept;
    [[nodiscard]] std::size_t sampleCount() const noexcept;
    [[nodiscard]] std::uint64_t volumeRevision() const noexcept;
    [[nodiscard]] const Path& sourcePath() const noexcept;
    [[nodiscard]] std::optional<NavigationTrajectorySample> sample(float distance) const noexcept;
    [[nodiscard]] std::optional<NavigationTrajectorySample>
    sampleNormalized(float normalizedDistance) const noexcept;

    /// Rebuilds only the continuous curve over retained topology toward @p destination.
    /// It never performs a new graph search and commits atomically on success.
    [[nodiscard]] NavigationTrajectoryBuildStatus retarget(const Volume& volume, Vec3 destination);

private:
    struct Implementation;
    explicit NavigationTrajectory(std::unique_ptr<Implementation> implementation);
    std::unique_ptr<Implementation> implementation_;
};

/// Optional trajectory and actionable build failure information.
struct NavigationTrajectoryBuildResult {
    std::optional<NavigationTrajectory> trajectory;
    NavigationTrajectoryBuildStatus status{NavigationTrajectoryBuildStatus::invalidPath};
    std::string message;

    [[nodiscard]] explicit operator bool() const noexcept {
        return trajectory.has_value() && status == NavigationTrajectoryBuildStatus::success;
    }
};

} // namespace beyond_the_stars
