#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/navigation_trajectory_state.h>
#include <rgn/motion/trajectory/smoothing.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/volume/volume.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "rgn/framework/memory/shared_budget_allocator.h"
#include "rgn/motion/trajectory/curve_certificate.h"
#include "rgn/motion/trajectory/smoothing_settings.h"
#include "rgn/motion/trajectory/uncertified_curve_candidate.h"

namespace rgn {
namespace {

using namespace trajectory_detail;

// A uniform swept tube cannot certify a curved span touching an allowed boundary: any positive
// curve-to-chord inflation rejects its endpoint. Leave/approach that endpoint on a certified
// straight span, then start bending inside. The inserted knot is collinear with its neighbours,
// so its shared tangent keeps the same direction. This uses the same oracle, never an epsilon
// exemption for boundary contact. Only built-in comfort may add these private fitting knots.
std::array<bool, 2> addBoundaryRuns(std::vector<Vec3>& points,
                                    const TrajectoryConstraint& constraint,
                                    const NavigationTrajectorySettings& settings) {
    std::array<bool, 2> guards{};
    if (points.size() < 3 || points.size() > settings.maximumSamples
        || settings.maximumSamples - points.size() < 2)
        return guards;
    const float radius = settings.agentRadius + settings.maximumCurveDeviation;
    guards[0] = !constraint.permitsSegment(points.front(), points.front(), radius);
    guards[1] = !constraint.permitsSegment(points.back(), points.back(), radius);
    // Append into owned storage before permuting: GCC 13's optimized vector insertion
    // diagnoses a possible null relocation despite the nonempty input contract.
    if (guards[0]) {
        points.push_back(lerp(points[0], points[1], .25F));
        std::rotate(points.begin() + 1, points.end() - 1, points.end());
    }
    if (guards[1]) {
        points.push_back(lerp(points.back(), points[points.size() - 2], .25F));
        std::iter_swap(points.end() - 2, points.end() - 1);
    }
    return guards;
}

void refreshBoundaryRuns(std::vector<Vec3>& points, const std::array<bool, 2>& guards) {
    if (guards[0])
        points[1] = lerp(points.front(), points[2], .25F);
    if (guards[1])
        points[points.size() - 2] = lerp(points.back(), points[points.size() - 3], .25F);
}

bool repairBoundaryKnots(const Path& source,
                         std::vector<Vec3>& points,
                         const std::vector<std::uint8_t>& invalid,
                         std::vector<std::uint8_t>& attempted,
                         const TrajectoryConstraint& constraint,
                         float radius,
                         float maximumOffset) {
    bool changed = false;
    // Visit both directions: a repaired corner can free a preceding straight run
    // in the same iteration. Each nonzero candidate pair is still attempted once.
    for (int pass = 0; pass < 2; ++pass) {
        for (std::size_t offsetIndex = 1; offsetIndex + 1 < points.size(); ++offsetIndex) {
            const std::size_t index = pass == 0 ? offsetIndex : points.size() - 1 - offsetIndex;
            if (!invalid[index] || attempted[index])
                continue;
            const Vec3 origin = source.points[index].position;
            const Vec3 previous = points[index - 1] - origin;
            const Vec3 next = points[index + 1] - origin;
            const float previousLength = previous.length();
            const float nextLength = next.length();
            if (previousLength <= trajectoryEpsilon || nextLength <= trajectoryEpsilon)
                continue;
            // The midpoint of equal-length incident legs defines two opposite bisector candidates,
            // each at most the shorter leg away. Prefer the outside of a concave turn, then try the
            // inside for a convex boundary. No world-scale tolerance or new search is involved.
            // Backtrack the pair when a long source leg would leave a narrow corridor.
            // Endpoints and diagnostic Path stay fixed; work remains bounded per knot.
            // Tangent shrinking alone cannot free a knot sitting on a corridor boundary.
            const float legLength = std::min({previousLength,
                                              nextLength,
                                              distance(source.points[index - 1].position, origin),
                                              distance(source.points[index + 1].position, origin)});
            Vec3 offset = (previous / previousLength + next / nextLength) * (0.5F * legLength);
            if (offset.length() > maximumOffset)
                offset = offset.normalized(0) * maximumOffset;
            // Densified straight boundary runs have no bisector until a neighboring corner moves.
            // Do not consume their one attempt on a numerically zero offset.
            // Subdivision introduces coordinate-rounding bends on a straight run.
            // Do not spend its one repair on that noise before its neighbour moves.
            // This only selects candidates; the swept oracle keeps its exact limits.
            const float coordinateScale = std::max({std::abs(origin.x),
                                                    std::abs(origin.y),
                                                    std::abs(origin.z),
                                                    previousLength,
                                                    nextLength});
            const float rounding = 8 * std::numeric_limits<float>::epsilon() * coordinateScale;
            if (offset.lengthSquared() <= rounding * rounding)
                continue;
            attempted[index] = 1;
            bool repaired = false;
            for (int reduction = 0; reduction < 8 && !repaired; ++reduction) {
                for (const Vec3 candidate : {origin - offset, origin + offset}) {
                    if (candidate.finite() && constraint.contains(candidate)
                        && constraint.permitsSegment(points[index - 1], candidate, radius)
                        && constraint.permitsSegment(candidate, points[index + 1], radius)) {
                        points[index] = candidate;
                        changed = repaired = true;
                        break;
                    }
                }
                offset *= .5F;
            }
        }
    }
    return changed;
}

} // namespace

bool NavigationTrajectorySettings::valid() const noexcept {
    return std::isfinite(agentRadius) && agentRadius >= 0.0F && std::isfinite(tangentScale)
           && tangentScale >= 0.0F && tangentScale <= 2.0F && std::isfinite(maximumChordLength)
           && maximumChordLength > 0.0F && std::isfinite(maximumCurveDeviation)
           && maximumCurveDeviation > 0.0F && maximumSamples >= 2 && maximumRepairIterations > 0;
}

bool NavigationTrajectorySample::valid() const noexcept {
    return position.finite() && tangent.finite() && facing.finite()
           && tangent.lengthSquared() > 0.5F && facing.lengthSquared() > 0.5F
           && std::isfinite(distance) && distance >= 0.0F && std::isfinite(normalizedDistance)
           && normalizedDistance >= 0.0F && normalizedDistance <= 1.0F && std::isfinite(curvature)
           && curvature >= 0.0F;
}

NavigationTrajectory::NavigationTrajectory() = default;
std::size_t NavigationTrajectory::ownedStorageBytes() const noexcept {
    return implementation_ ? sizeof(Implementation) + pathOwnedStorageBytes(implementation_->source)
                                 + implementation_->segments.capacity() * sizeof(CurveSegment)
                                 + implementation_->samples.capacity() * sizeof(ArcSample)
                           : 0;
}
NavigationTrajectory::~NavigationTrajectory() = default;
NavigationTrajectory::NavigationTrajectory(NavigationTrajectory&&) noexcept = default;
NavigationTrajectory& NavigationTrajectory::operator=(NavigationTrajectory&&) noexcept = default;
NavigationTrajectory::NavigationTrajectory(std::unique_ptr<Implementation> implementation)
    : implementation_(std::move(implementation)) {}

NavigationTrajectoryBuildResult NavigationTrajectory::build(const Path& path,
                                                            const Volume& volume,
                                                            NavigationTrajectorySettings settings,
                                                            SmoothingSettings smoothing) {
    return build(path, VolumeTrajectoryConstraint(volume), settings, std::move(smoothing));
}

NavigationTrajectoryBuildResult NavigationTrajectory::build(const Path& path,
                                                            const TrajectoryConstraint& constraint,
                                                            NavigationTrajectorySettings settings,
                                                            SmoothingSettings smoothing) {
    return build(path, constraint, settings, std::move(smoothing), {});
}
NavigationTrajectoryBuildResult
NavigationTrajectory::build(const Path& path,
                            const TrajectoryConstraint& constraint,
                            NavigationTrajectorySettings settings,
                            SmoothingSettings smoothing,
                            const std::shared_ptr<RetainedMemoryBudget>& memoryBudget) {
    bool geometricRefusalsOnly = true;
    return buildCandidate(path,
                          constraint,
                          settings,
                          std::move(smoothing),
                          memoryBudget,
                          true,
                          geometricRefusalsOnly);
}

NavigationTrajectoryBuildResult
NavigationTrajectory::buildCandidate(const Path& path,
                                     const TrajectoryConstraint& constraint,
                                     NavigationTrajectorySettings settings,
                                     SmoothingSettings smoothing,
                                     const std::shared_ptr<RetainedMemoryBudget>& memoryBudget,
                                     bool refineUncertified,
                                     bool& geometricRefusalsOnly) {
    // Pin before contains/stamp/strategy callbacks can release or reseat their
    // caller's handle. Every recursive fitter and allocation keeps this same
    // user-selected ledger. O(1) added handle/storage; allocation, callbacks,
    // reference-count contention and final destruction retain separate costs.
    // NOLINTNEXTLINE(performance-unnecessary-copy-initialization): required ownership pin.
    const auto budget = memoryBudget;
    if (!settings.valid() || !smoothing.valid())
        return {
            {}, NavigationTrajectoryBuildStatus::invalidSettings, "invalid trajectory settings"};
    if (!path.discontinuities.empty() || !path.portalTraversals.empty())
        return {{},
                NavigationTrajectoryBuildStatus::invalidPath,
                "split traversal actions before smoothing"};
    if (path.points.size() < 2)
        return {{},
                NavigationTrajectoryBuildStatus::invalidPath,
                "a trajectory requires at least two path points"};
    if (path.points.size() > settings.maximumSamples)
        return {{},
                NavigationTrajectoryBuildStatus::sampleBudgetExceeded,
                "trajectory source exceeds the sample budget"};
    for (const PathPoint& point : path.points)
        if (!point.position.finite() || !constraint.contains(point.position))
            return {{},
                    NavigationTrajectoryBuildStatus::invalidPath,
                    "path point lies outside the trajectory constraint"};

    const auto expectedStamp = constraint.stamp();
    const auto publish = [&](NavigationTrajectoryBuildResult candidate) {
        if (constraint.stamp() != expectedStamp)
            return NavigationTrajectoryBuildResult{
                {},
                NavigationTrajectoryBuildStatus::invalidPath,
                "trajectory constraint changed during selection"};
        return candidate;
    };
    const auto quality = [&](const NavigationTrajectory& curve) {
        // One common objective evaluates the actual fitted curve, not only its knots.
        // Clearance uses uniform arc samples. Bending integrates inside adaptive spans
        // so a fixed grid cannot systematically skip short turns. Work is sample-budget bounded.
        double roomPenalty = 0;
        constexpr std::size_t checks = 128;
        for (std::size_t i = 0; i <= checks; ++i) {
            const auto sample = curve.sampleNormalized(static_cast<float>(i) / checks);
            if (!sample)
                return std::numeric_limits<double>::infinity();
            if (smoothing.clearanceWeight > 0 && smoothing.preferredClearance > 0) {
                const float deficit = 1
                                      - constraint.preferredRoom(sample->position,
                                                                 settings.agentRadius,
                                                                 smoothing.preferredClearance)
                                            / smoothing.preferredClearance;
                roomPenalty += static_cast<double>(deficit) * static_cast<double>(deficit);
            }
        }
        const double scale = static_cast<double>(smoothing.maximumKnotOffset);
        const double length = static_cast<double>(curve.length());
        double bendingIntegral = 0, previousSquared = 0;
        float previousDistance = 0;
        if (smoothing.curvatureWeight > 0) {
            for (const auto& knot : curve.implementation_->samples) {
                const float interval = (knot.distance - previousDistance) / 4;
                for (int part = 1; part <= 4; ++part) {
                    const auto sample =
                        curve.sample(previousDistance + interval * static_cast<float>(part));
                    if (!sample)
                        return std::numeric_limits<double>::infinity();
                    const double squared = static_cast<double>(sample->curvature)
                                           * static_cast<double>(sample->curvature);
                    bendingIntegral +=
                        .5 * (squared + previousSquared) * static_cast<double>(interval);
                    previousSquared = squared;
                }
                previousDistance = knot.distance;
            }
        }
        return length / scale
               + static_cast<double>(smoothing.curvatureWeight) * scale * bendingIntegral
               + static_cast<double>(smoothing.clearanceWeight) * length / scale * roomPenalty
                     / (checks + 1);
    };
    NavigationTrajectoryBuildResult baseline;
    double baselineScore = std::numeric_limits<double>::infinity();
    if (!smoothing.strategy && smoothingOptimizer(smoothing.mode) != SmoothingOptimizer::none) {
        auto rounded = smoothing;
        rounded.mode = smoothingMode(smoothingCurve(smoothing.mode), SmoothingOptimizer::none);
        baseline = buildCandidate(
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
                return publish(std::move(baseline));
        }
    }
    const auto charge = [&](std::size_t count, std::size_t bytes, std::size_t extra = 0) {
        std::optional<RetainedMemoryBudget::Reservation> lease;
        if (budget) {
            if (count > (std::numeric_limits<std::size_t>::max() - extra) / bytes)
                throw foundation_detail::MemoryBudgetExceeded{};
            lease = budget->tryReserve(count * bytes + extra);
            if (!lease)
                throw foundation_detail::MemoryBudgetExceeded{};
        }
        return lease;
    };
    auto retained = charge(1, sizeof(Implementation), pathOwnedStorageBytes(path));
    // Existing knot optimizers use bounded std::vector buffers. Admit their simultaneous
    // worst-case storage (including vector growth and up to three inserted fitting knots).
    // Large adaptive samples and segments below instead use the exact shared allocator.
    if (path.points.size() > std::numeric_limits<std::size_t>::max() - 3)
        throw foundation_detail::MemoryBudgetExceeded{};
    auto scratch =
        charge(path.points.size() + 3,
               8 * sizeof(Vec3) + 2 * sizeof(PathPoint) + sizeof(float) + 2 * sizeof(std::uint8_t));
    auto implementation = std::make_unique<Implementation>(budget, std::move(retained));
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
        bool allValid = true;
        implementation->samples.push_back({path.points.front().position, 0.0F, 0.0F, 0});
        for (std::size_t index = 0; index + 1 < points.size(); ++index) {
            const bool boundaryRun =
                (boundaryRuns[0] && index == 0) || (boundaryRuns[1] && index + 2 == points.size());
            const CurveSegment segment = CurveSegment{
                points[index],
                points[index + 1],
                tangents[index].second * candidates.tangentFactor(index),
                tangents[index + 1].first * candidates.tangentFactor(index + 1),
                boundaryRun || smoothingCurve(smoothing.mode) == SmoothingCurve::polyline};
            const auto status =
                CurveIntervalCertificate(
                    settings, constraint, flattened, candidates.refining(), geometricRefusalsOnly)
                    .validate(segment);
            if (status != NavigationTrajectoryBuildStatus::success) {
                allValid = false;
                failure = status;
                invalid[index] = 1;
                invalid[index + 1] = 1;
                continue;
            }
            if (implementation->samples.size() + flattened.size() - 1 > settings.maximumSamples) {
                allValid = false;
                failure = NavigationTrajectoryBuildStatus::sampleBudgetExceeded;
                break;
            }
            implementation->segments.push_back(segment);
            for (std::size_t sampleIndex = 1; sampleIndex < flattened.size(); ++sampleIndex) {
                implementation->length +=
                    distance(flattened[sampleIndex - 1].second, flattened[sampleIndex].second);
                implementation->samples.push_back({flattened[sampleIndex].second,
                                                   flattened[sampleIndex].first,
                                                   implementation->length,
                                                   index});
            }
        }
        if (allValid && implementation->segments.size() + 1 == points.size()) {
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
        if (failure == NavigationTrajectoryBuildStatus::sampleBudgetExceeded) {
            if (baseline)
                return publish(std::move(baseline));
            return {{}, failure, "trajectory sample budget exceeded"};
        }
        if (candidates.refining()) {
            if (!geometricRefusalsOnly)
                break;
            if (constraint.stamp() != implementation->stamp)
                return {{},
                        NavigationTrajectoryBuildStatus::invalidPath,
                        "trajectory constraint changed before repaired certification"};
            if (!candidates.selectRepaired())
                break;
            continue;
        }
        if (repair == settings.maximumRepairIterations) {
            // Keep every previously certified incumbent, including the rounded
            // baseline, before spending any added certificate queries or samples.
            // Only failed geometric certification can reach this final stage.
            if (!refineUncertified || baseline || !geometricRefusalsOnly)
                break;
            if (constraint.stamp() != implementation->stamp)
                return {{},
                        NavigationTrajectoryBuildStatus::invalidPath,
                        "trajectory constraint changed before certification"};
            // Exchange existing private fitting buffers to certify the ORIGINAL
            // proposal first, then its already repaired alternative if needed.
            // Never rerun smoothing/repairs or refund callback credits. For N knots,
            // selection costs O(N) time/O(1) added storage without another admission.
            // At most two O(N(S+P)) certificate passes (O(S+NP) per successful pass
            // under global sample admission) use sample cap S/parameter depth P.
            // Stack O(P), existing retained/scratch O(N+S), same quotas/ledger.
            // Oracle, tangent computation, allocation/destruction costs are separate;
            // no CPU speedup claimed. Evidence: curve-repaired-certificate-20261020.
            candidates.selectOriginal();
            continue;
        }
        ++repair;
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
            continue;
        for (std::size_t index = 0; index < tangentFactors.size(); ++index)
            if (invalid[index])
                tangentFactors[index] *= 0.5F;
    }
    if (baseline)
        return publish(std::move(baseline));
    return {{}, failure, "no collision-free continuous curve was found"};
}

bool NavigationTrajectory::valid() const noexcept {
    return implementation_ && !implementation_->segments.empty()
           && implementation_->samples.size() >= 2 && implementation_->length > 0.0F;
}

bool NavigationTrajectory::validFor(const Volume& volume) const noexcept {
    return validFor(VolumeTrajectoryConstraint(volume));
}

bool NavigationTrajectory::validFor(const TrajectoryConstraint& constraint) const {
    return valid() && implementation_->stamp == constraint.stamp();
}

float NavigationTrajectory::clearanceRadius() const noexcept {
    return implementation_ ? implementation_->settings.agentRadius : 0.0F;
}

float NavigationTrajectory::length() const noexcept {
    return valid() ? implementation_->length : 0.0F;
}

std::size_t NavigationTrajectory::segmentCount() const noexcept {
    return valid() ? implementation_->segments.size() : 0;
}

std::size_t NavigationTrajectory::sampleCount() const noexcept {
    return valid() ? implementation_->samples.size() : 0;
}

std::uint64_t NavigationTrajectory::volumeRevision() const noexcept {
    return valid() ? implementation_->stamp.revision : 0;
}

const Path& NavigationTrajectory::sourcePath() const noexcept {
    static const Path empty;
    return valid() ? implementation_->source : empty;
}

NavigationTrajectoryBuildStatus NavigationTrajectory::retarget(const Volume& volume,
                                                               Vec3 destination) {
    return retarget(VolumeTrajectoryConstraint(volume), destination);
}

NavigationTrajectoryBuildStatus
NavigationTrajectory::retarget(const TrajectoryConstraint& constraint, Vec3 destination) {
    if (!valid() || !destination.finite())
        return NavigationTrajectoryBuildStatus::invalidPath;
    auto lease = implementation_->memoryBudget ? implementation_->memoryBudget->tryReserve(
                                                     pathOwnedStorageBytes(implementation_->source))
                                               : std::optional<RetainedMemoryBudget::Reservation>{};
    if (implementation_->memoryBudget && !lease)
        return NavigationTrajectoryBuildStatus::sampleBudgetExceeded;
    Path candidate = implementation_->source;
    candidate.points.back().position = destination;
    auto rebuilt = build(candidate,
                         constraint,
                         implementation_->settings,
                         implementation_->smoothing,
                         implementation_->memoryBudget);
    if (!rebuilt)
        return rebuilt.status;
    *this = std::move(*rebuilt.trajectory);
    return NavigationTrajectoryBuildStatus::success;
}

} // namespace rgn
