#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/trajectory/fitting/attempt.h>
#include <rgn/motion/trajectory/fitting/pipeline.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/navigation_trajectory_state.h>
#include <rgn/motion/trajectory/smoothing.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/motion/trajectory/uncertified_curve_candidate.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <utility>
#include <vector>
namespace rgn {
using namespace trajectory_detail;
using namespace trajectory_detail::fitting;
double NavigationTrajectory::Implementation::FittingAttempt::quality(
    const NavigationTrajectory& curve) const {
    return fitting::quality(curve, curve.implementation_->samples, constraint, settings, smoothing);
}
NavigationTrajectoryBuildResult NavigationTrajectory::Implementation::FittingAttempt::publish(
    NavigationTrajectoryBuildResult candidate) const {
    if (constraint.stamp() != expectedStamp)
        return NavigationTrajectoryBuildResult{{},
                                               NavigationTrajectoryBuildStatus::invalidPath,
                                               "trajectory constraint changed during selection"};
    return candidate;
}
bool NavigationTrajectory::Implementation::FittingAttempt::prepareBaseline() {
    if (!smoothing.strategy && smoothingOptimizer(smoothing.mode) != SmoothingOptimizer::none) {
        auto rounded = smoothing;
        rounded.mode = smoothingMode(smoothingCurve(smoothing.mode), SmoothingOptimizer::none);
        baseline = NavigationTrajectory::buildCandidate(
            path, constraint, settings, rounded, budget, false, geometricRefusalsOnly);
        if (baseline) {
            baseline.trajectory->implementation_->smoothing = smoothing;
            baselineScore = quality(*baseline.trajectory);
            const double lowerBound = static_cast<double>(distance(path.points.front().position,
                                                                   path.points.back().position))
                                      / static_cast<double>(smoothing.maximumKnotOffset);
            if (baselineScore
                <= lowerBound
                       * (1 + 8 * static_cast<double>(std::numeric_limits<float>::epsilon())))
                return true;
        }
    }
    return false;
}
std::optional<RetainedMemoryBudget::Reservation>
NavigationTrajectory::Implementation::FittingAttempt::charge(std::size_t count,
                                                             std::size_t bytes,
                                                             std::size_t extra) const {
    std::optional<RetainedMemoryBudget::Reservation> lease;
    if (budget) {
        if (count > (std::numeric_limits<std::size_t>::max() - extra) / bytes)
            throw foundation_detail::MemoryBudgetExceeded{};
        lease = budget->tryReserve(count * bytes + extra);
        if (!lease)
            throw foundation_detail::MemoryBudgetExceeded{};
    }
    return lease;
}
// The owner admits before allocating, keeps incumbent/candidate charges alive
// together and destroys borrowed refinement state before its workspace. O(P+S)
// retained/scratch bounds are unchanged; no second ledger or work grant exists.
NavigationTrajectoryBuildResult NavigationTrajectory::Implementation::FittingAttempt::fit() {
    auto retained =
        charge(1, sizeof(NavigationTrajectory::Implementation), pathOwnedStorageBytes(path));
    // Existing knot optimizers use bounded std::vector buffers. Admit their simultaneous
    // worst-case storage (including vector growth and up to three inserted fitting knots).
    // Large adaptive samples and segments below instead use the exact shared allocator.
    if (path.points.size() > std::numeric_limits<std::size_t>::max() - 3)
        throw foundation_detail::MemoryBudgetExceeded{};
    auto scratch =
        charge(path.points.size() + 3,
               8 * sizeof(Vec3) + 2 * sizeof(PathPoint) + sizeof(float) + 2 * sizeof(std::uint8_t));
    auto implementation =
        std::make_unique<NavigationTrajectory::Implementation>(budget, std::move(retained));
    implementation->settings = settings;
    implementation->smoothing = smoothing;
    implementation->source = path;
    implementation->stamp = constraint.stamp();
    std::vector<Vec3> points;
    points.reserve(path.points.size());
    for (const auto& point : path.points)
        points.push_back(point.position);
    if (!trajectory_detail::smoothKnots(points, constraint, settings.agentRadius, smoothing))
        return {{},
                NavigationTrajectoryBuildStatus::customSmoothingFailed,
                "custom smoothing proposal rejected"};
    // The authored Path and the smoothing callback retain every source point.
    // Only the private geometric proposal is compacted, after that callback:
    // adjacent equal positions describe no polynomial interval or motion event.
    // Keep nonadjacent revisits and the exact final value (including signed zero).
    // For P proposal knots this adds O(P) comparisons, O(1) auxiliary storage,
    // and no allocation; vector capacity and the admitted O(P) scratch stay live.
    // Source quotas/callback work were already charged and are never refunded.
    // Downstream fitting/certification, callbacks and reclamation keep their own
    // costs; removing empty spans is not a general asymptotic or CPU-gain claim.
    const auto endpoint = points.back();
    points.erase(std::unique(points.begin(), points.end()), points.end());
    points.back() = endpoint;
    if (points.size() < 2) {
        geometricRefusalsOnly = false;
        return {{},
                NavigationTrajectoryBuildStatus::invalidPath,
                "a trajectory requires nonzero fitting spans"};
    }
    const auto boundaryRuns = !smoothing.strategy
                                      && smoothingCurve(smoothing.mode) != SmoothingCurve::polyline
                                      && smoothing.mode != SmoothingMode::cubicHermite
                                  ? addBoundaryRuns(points, constraint, settings)
                                  : std::array<bool, 2>{};
    // Private proposal/repair workspace; authored source remains in implementation->source.
    // Only after ordinary repair closes may candidate selection exchange its positions.
    Path fittingWorkspace;
    for (const auto point : points)
        fittingWorkspace.points.push_back({point});
    std::vector<std::uint8_t> knotRepairAttempted(points.size(), 0);
    if (boundaryRuns[0])
        knotRepairAttempted[1] = 1;
    if (boundaryRuns[1])
        knotRepairAttempted[points.size() - 2] = 1;
    std::vector<float> tangentFactors(points.size(), 1.0F);
    foundation_detail::SharedBudgetVector<std::pair<float, Vec3>> flattened{
        foundation_detail::SharedBudgetAllocator<std::pair<float, Vec3>>{budget.get()}};
    return refine({implementation,
                   points,
                   boundaryRuns,
                   fittingWorkspace,
                   knotRepairAttempted,
                   tangentFactors,
                   flattened});
}
NavigationTrajectoryBuildResult
NavigationTrajectory::Implementation::FittingAttempt::refine(const Refinement& work) {
    auto& implementation = work.implementation;
    auto& points = work.points;
    const auto& boundaryRuns = work.boundaryRuns;
    auto& fittingWorkspace = work.fittingWorkspace;
    auto& tangentFactors = work.tangentFactors;
    auto& flattened = work.flattened;
    NavigationTrajectoryBuildStatus failure = NavigationTrajectoryBuildStatus::noCollisionFreeCurve;

    std::size_t repair{};
    CurveCertificationCandidates candidates(points, tangentFactors, fittingWorkspace.points);
    for (;;) {
        refreshBoundaryRuns(points, boundaryRuns);
        const auto tangents = trajectory_detail::curveTangents(
            points, smoothingCurve(smoothing.mode), settings.tangentScale);
        implementation->segments.clear();
        implementation->samples.clear();
        implementation->length = 0.0F;
        std::vector<std::uint8_t> invalid(points.size(), 0);
        implementation->samples.push_back({path.points.front().position, 0.0F, 0.0F, 0});
        const bool allValid = appendCertifiedCurve({points,
                                                    tangents,
                                                    boundaryRuns,
                                                    candidates,
                                                    settings,
                                                    smoothing,
                                                    constraint,
                                                    flattened,
                                                    geometricRefusalsOnly},
                                                   {implementation->segments,
                                                    implementation->samples,
                                                    implementation->length,
                                                    invalid,
                                                    failure});
        if (allValid && implementation->segments.size() + 1 == points.size()) {
            return publishCertified(implementation);
        }
        if (failure == NavigationTrajectoryBuildStatus::sampleBudgetExceeded)
            return publishFailure(failure, "trajectory sample budget exceeded");
        const auto selection = selectNextCandidate({settings,
                                                    constraint,
                                                    implementation->stamp,
                                                    repair,
                                                    refineUncertified,
                                                    static_cast<bool>(baseline),
                                                    geometricRefusalsOnly},
                                                   candidates);
        if (selection.stage == CandidateStage::invalidated)
            return {{}, NavigationTrajectoryBuildStatus::invalidPath, selection.message};
        if (selection.stage == CandidateStage::exhausted)
            break;
        if (selection.stage == CandidateStage::certify)
            continue;
        ++repair;
        repairKnots(work, invalid);
    }
    return publishFailure(failure, "no collision-free continuous curve was found");
}
NavigationTrajectoryBuildResult
NavigationTrajectory::Implementation::FittingAttempt::publishCertified(
    std::unique_ptr<NavigationTrajectory::Implementation>& implementation) {
    if (constraint.stamp() != implementation->stamp)
        return {{},
                NavigationTrajectoryBuildStatus::invalidPath,
                "trajectory constraint changed during validation"};
    NavigationTrajectory trajectory{std::move(implementation)};
    if (baseline && quality(trajectory) >= baselineScore)
        return publish(std::move(baseline));
    return publish({std::optional<NavigationTrajectory>{std::move(trajectory)},
                    NavigationTrajectoryBuildStatus::success,
                    {}});
}
NavigationTrajectoryBuildResult
NavigationTrajectory::Implementation::FittingAttempt::publishFailure(
    NavigationTrajectoryBuildStatus failure, const char* message) {
    if (baseline)
        return publish(std::move(baseline));
    return {{}, failure, message};
}
void NavigationTrajectory::Implementation::FittingAttempt::repairKnots(
    const Refinement& work, const std::vector<std::uint8_t>& invalid) const {
    auto& points = work.points;
    const auto& fittingWorkspace = work.fittingWorkspace;
    auto& knotRepairAttempted = work.knotRepairAttempted;
    auto& tangentFactors = work.tangentFactors;
    if (!smoothing.strategy && smoothingCurve(smoothing.mode) != SmoothingCurve::polyline
        && repairBoundaryKnots(fittingWorkspace,
                               points,
                               invalid,
                               knotRepairAttempted,
                               constraint,
                               settings.agentRadius,
                               smoothing.mode == SmoothingMode::cubicHermite
                                   ? std::numeric_limits<float>::infinity()
                                   : smoothing.maximumKnotOffset))
        return;
    for (std::size_t index = 0; index < tangentFactors.size(); ++index)
        if (invalid[index])
            tangentFactors[index] *= 0.5F;
}
} // namespace rgn
