#pragma once
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/navigation_trajectory_state.h>
#include <rgn/motion/trajectory/smoothing_settings.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <utility>
#include <vector>
namespace rgn {
// One synchronous private build attempt. The public entry pins the selected
// ledger before validation callbacks. Its owned parameter values, source,
// constraint and pin outlive this borrowed context. The incumbent is retained
// across candidate construction on that SAME ledger; no release refunds work.
// No world publication or execution authority belongs to this numerical owner.
struct NavigationTrajectory::Implementation::FittingAttempt {
    const Path& path;
    const TrajectoryConstraint& constraint;
    const NavigationTrajectorySettings& settings;
    const SmoothingSettings& smoothing;
    const std::shared_ptr<RetainedMemoryBudget>& budget;
    bool refineUncertified;
    bool& geometricRefusalsOnly;
    TrajectoryConstraintStamp expectedStamp;
    NavigationTrajectoryBuildResult baseline{};
    double baselineScore{std::numeric_limits<double>::infinity()};
    struct Refinement {
        std::unique_ptr<NavigationTrajectory::Implementation>& implementation;
        std::vector<Vec3>& points;
        const std::array<bool, 2>& boundaryRuns;
        Path& fittingWorkspace;
        std::vector<std::uint8_t>& knotRepairAttempted;
        std::vector<float>& tangentFactors;
        foundation_detail::SharedBudgetVector<std::pair<float, Vec3>>& flattened;
    };
    bool prepareBaseline();
    double quality(const NavigationTrajectory&) const;
    NavigationTrajectoryBuildResult publish(NavigationTrajectoryBuildResult) const;
    std::optional<RetainedMemoryBudget::Reservation>
    charge(std::size_t, std::size_t, std::size_t extra = 0) const;
    NavigationTrajectoryBuildResult fit();
    NavigationTrajectoryBuildResult refine(const Refinement&);
    NavigationTrajectoryBuildResult
    publishCertified(std::unique_ptr<NavigationTrajectory::Implementation>&);
    NavigationTrajectoryBuildResult publishFailure(NavigationTrajectoryBuildStatus, const char*);
    void repairKnots(const Refinement&, const std::vector<std::uint8_t>&) const;
};
} // namespace rgn
