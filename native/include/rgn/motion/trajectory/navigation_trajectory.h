#pragma once

#include <rgn/motion/trajectory/smoothing_settings.h>
#include <rgn/navigation/configuration/navigation_defaults.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

namespace rgn {

namespace trajectory_detail {
struct PositionSampling;
struct PrefixCapture;
}

class Volume;
class RetainedMemoryBudget;
struct NavigationTrajectoryBuildResult;

/// Curve fitting, clearance and adaptive-sampling policy.
struct NavigationTrajectorySettings {
    float agentRadius{configuration::defaults::trajectory::fitting::agentRadius};
    float tangentScale{configuration::defaults::trajectory::fitting::tangentScale};
    float maximumChordLength{configuration::defaults::trajectory::fitting::maximumChordLength};
    float maximumCurveDeviation{
        configuration::defaults::trajectory::fitting::maximumCurveDeviation};
    std::size_t maximumSamples{configuration::defaults::trajectory::fitting::maximumSamples};
    std::size_t maximumRepairIterations{
        configuration::defaults::trajectory::fitting::maximumRepairIterations};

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
    customSmoothingFailed,
};

/// Immutable-topology, continuous collision-checked route representation.
///
/// The curve is addressed by an adaptive chord-length approximation to arc length. A trajectory
/// retains its source Path and constraint stamp, allowing callers to reject stale motion.
///
/// @par Strategy and natural-motion invariant
/// Cubic Hermite spans are adaptively sampled and collision-checked. Ordinary connected spans must
/// preserve tangent continuity and must not introduce tessellation zigzags, loops or abrupt facing
/// changes. Discontinuities belong to explicit traversal actions rather than curve fitting.
///
/// @par Resource and failure policy
/// maximumSamples and maximumRepairIterations bound memory/work. Invalid tangents are reduced
/// locally. An interior fitting knot may try two opposite bisector candidates defined by the
/// midpoint of equal-length incident legs, with at most eight halving trials, to leave a corridor
/// boundary. Each displacement is bounded by the shorter source leg; endpoints and the complete
/// source Path remain unchanged. Both incident chords must pass the oracle before the candidate is
/// retained, and all cubic spans are then recertified with shared knot tangents. There is no new
/// provider search. Forward and reverse visits propagate repairs through aligned subdivisions.
/// Coordinate-rounding offsets do not consume a knot's single candidate pair; no collision
/// tolerance is changed. Scratch remains O(source points + samples); knot repair adds at most 32
/// swept-chord checks per interior source point over the whole build, within the existing repair
/// iterations. Failure returns a NavigationTrajectoryBuildStatus and never publishes a partially
/// validated curve. Samples are addressed by arc length so look-ahead is independent of mesh point
/// density. TrajectoryConstraint supplies the swept-chord oracle for each domain without
/// duplicating the fitting algorithm. Its snapshot stamp is checked before publication.
/// Ground regression: ground-trajectory (rasterized L, mirror/reverse/translation/narrow corridor,
/// convex boundary, impossible inset and sample exhaustion). Common-oracle regression:
/// trajectory-shape. This geometric correction makes no latency or physical-execution claim.
class NavigationTrajectory final {
public:
    NavigationTrajectory();
    ~NavigationTrajectory();
    NavigationTrajectory(NavigationTrajectory&&) noexcept;
    NavigationTrajectory& operator=(NavigationTrajectory&&) noexcept;
    NavigationTrajectory(const NavigationTrajectory&) = delete;
    NavigationTrajectory& operator=(const NavigationTrajectory&) = delete;

    [[nodiscard]] static NavigationTrajectoryBuildResult
    build(const Path& path,
          const Volume& volume,
          NavigationTrajectorySettings settings = {},
          SmoothingSettings smoothing = {});
    [[nodiscard]] static NavigationTrajectoryBuildResult
    build(const Path& path,
          const TrajectoryConstraint& constraint,
          NavigationTrajectorySettings settings = {},
          SmoothingSettings smoothing = {});

    /// Existing certified repairs/baselines remain incumbents. If all configured repairs
    /// fail geometrically, tighter swept certificates try the original proposal, then the last
    /// already repaired state; no additional repair, smoothing callback or work refund occurs.
    /// Both states reuse existing private fitting buffers, with no added retained allocation.
    /// Same fitter with admission before retained curve/source storage and bounded fitting
    /// scratch allocations. Shared corridors and memory owned by host callbacks are excluded.
    /// Budget refusal throws std::bad_alloc before publication; ordinary calls are unbudgeted.
    [[nodiscard]] static NavigationTrajectoryBuildResult
    build(const Path& path,
          const TrajectoryConstraint& constraint,
          NavigationTrajectorySettings settings,
          SmoothingSettings smoothing,
          const std::shared_ptr<RetainedMemoryBudget>& memoryBudget);

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] bool validFor(const Volume& volume) const noexcept;
    [[nodiscard]] bool validFor(const TrajectoryConstraint& constraint) const;
    [[nodiscard]] float length() const noexcept;
    /// Clearance used by fitting, excluding its additional curve-to-chord error bound.
    [[nodiscard]] float clearanceRadius() const noexcept;
    [[nodiscard]] std::size_t segmentCount() const noexcept;
    [[nodiscard]] std::size_t sampleCount() const noexcept;
    /// Owned implementation/path/curve/sample storage, excluding shared corridor snapshots.
    [[nodiscard]] std::size_t ownedStorageBytes() const noexcept;
    [[nodiscard]] std::uint64_t volumeRevision() const noexcept;
    [[nodiscard]] const Path& sourcePath() const noexcept;
    [[nodiscard]] std::optional<NavigationTrajectorySample> sample(float distance) const noexcept;
    [[nodiscard]] std::optional<NavigationTrajectorySample>
    sampleNormalized(float normalizedDistance) const noexcept;

    /// Sample a fitted span by its local polynomial parameter, preserving the fitting topology.
    /// This is not normalized arc length. It permits synchronizing an attached frame/shape with
    /// the same fitted span without duplicating spline evaluation. Invalid indices/parameters
    /// return no sample; collision-repaired knots describe the actual fitted geometry.
    [[nodiscard]] std::optional<NavigationTrajectorySample>
    sampleSpan(std::size_t segmentIndex, float parameter) const noexcept;

    /// Rebuilds only the continuous curve over retained topology toward @p destination.
    /// It never performs a new graph search and commits atomically on success.
    [[nodiscard]] NavigationTrajectoryBuildStatus retarget(const Volume& volume, Vec3 destination);
    [[nodiscard]] NavigationTrajectoryBuildStatus retarget(const TrajectoryConstraint& constraint,
                                                           Vec3 destination);

private:
    friend struct trajectory_detail::PositionSampling;
    friend struct trajectory_detail::PrefixCapture;
    // Coarse repair candidates share one geometric-refusal permission. Baseline
    // recursion cannot spend the optional refinement work before its incumbent wins.
    static NavigationTrajectoryBuildResult
    buildCandidate(const Path&,
                   const TrajectoryConstraint&,
                   NavigationTrajectorySettings,
                   SmoothingSettings,
                   const std::shared_ptr<RetainedMemoryBudget>&,
                   bool refineUncertified,
                   bool& geometricRefusalsOnly);
    [[nodiscard]] std::optional<NavigationTrajectorySample> sampleSpanAtDistance(
        std::size_t segmentIndex, float parameter, float selectedDistance) const noexcept;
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

} // namespace rgn
