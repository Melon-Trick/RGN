#include <rgn/motion/trajectory/curve_certificate.h>
#include <rgn/motion/trajectory/fitting/pipeline.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/navigation_trajectory_state.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/motion/trajectory/smoothing_settings.h>
#include <rgn/motion/trajectory/uncertified_curve_candidate.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <vector>
namespace rgn::trajectory_detail::fitting {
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

namespace {
struct BoundaryProposal {
    Vec3 origin;
    Vec3 offset;
};
// Pure geometric proposal, O(1) time/storage; preserve operation order and
// rounding guard. Source and private points are borrowed, never modified.
std::optional<BoundaryProposal> boundaryProposal(const Path& source,
                                                 const std::vector<Vec3>& points,
                                                 std::size_t index,
                                                 float maximumOffset) {
    const Vec3 origin = source.points[index].position;
    const Vec3 previous = points[index - 1] - origin;
    const Vec3 next = points[index + 1] - origin;
    const float previousLength = previous.length();
    const float nextLength = next.length();
    if (previousLength <= trajectoryEpsilon || nextLength <= trajectoryEpsilon)
        return std::nullopt;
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
    const float coordinateScale = std::max(
        {std::abs(origin.x), std::abs(origin.y), std::abs(origin.z), previousLength, nextLength});
    const float rounding = 8 * std::numeric_limits<float>::epsilon() * coordinateScale;
    if (offset.lengthSquared() <= rounding * rounding)
        return std::nullopt;
    return BoundaryProposal{origin, offset};
}
// Existing paired backtracking only: R reductions, two oracle candidates each.
// O(R) adapter work/O(1) storage; oracle work/throws are separate. Even an
// accepted pair keeps the original final local offset scaling operation.
bool tryBoundaryProposal(const BoundaryProposal& proposal,
                         std::vector<Vec3>& points,
                         std::size_t index,
                         const TrajectoryConstraint& constraint,
                         float radius) {
    const auto origin = proposal.origin;
    auto offset = proposal.offset;
    bool repaired = false;
    for (int reduction = 0; reduction < 8 && !repaired; ++reduction) {
        for (const Vec3 candidate : {origin - offset, origin + offset}) {
            if (candidate.finite() && constraint.contains(candidate)
                && constraint.permitsSegment(points[index - 1], candidate, radius)
                && constraint.permitsSegment(candidate, points[index + 1], radius)) {
                points[index] = candidate;
                repaired = true;
                break;
            }
        }
        offset *= .5F;
    }
    return repaired;
}
} // namespace
// Two ordered visits of N private knots: O(N*R) work/O(1) extra storage,
// excluding oracle costs. Attempt marks and source endpoints remain unchanged.
bool repairBoundaryKnots(const Path& source,
                         std::vector<Vec3>& points,
                         const std::vector<std::uint8_t>& invalid,
                         std::vector<std::uint8_t>& attempted,
                         const TrajectoryConstraint& constraint,
                         float radius,
                         float maximumOffset) {
    bool changed = false;
    for (int pass = 0; pass < 2; ++pass)
        for (std::size_t offsetIndex = 1; offsetIndex + 1 < points.size(); ++offsetIndex) {
            const auto index = pass == 0 ? offsetIndex : points.size() - 1 - offsetIndex;
            if (!invalid[index] || attempted[index])
                continue;
            const auto proposal = boundaryProposal(source, points, index, maximumOffset);
            if (!proposal)
                continue;
            attempted[index] = 1;
            if (tryBoundaryProposal(*proposal, points, index, constraint, radius))
                changed = true;
        }
    return changed;
}

// Ordered source scan: O(P) points/O(1) added storage, excluding oracle costs.
// Invalid settings/actions/sample count refuse before point callbacks as before.
std::optional<NavigationTrajectoryBuildResult>
validateSource(const Path& path,
               const TrajectoryConstraint& constraint,
               const NavigationTrajectorySettings& settings,
               const SmoothingSettings& smoothing) {
    if (!settings.valid() || !smoothing.valid())
        return NavigationTrajectoryBuildResult{
            {}, NavigationTrajectoryBuildStatus::invalidSettings, "invalid trajectory settings"};
    if (!path.discontinuities.empty() || !path.portalTraversals.empty())
        return NavigationTrajectoryBuildResult{{},
                                               NavigationTrajectoryBuildStatus::invalidPath,
                                               "split traversal actions before smoothing"};
    if (path.points.size() < 2)
        return NavigationTrajectoryBuildResult{{},
                                               NavigationTrajectoryBuildStatus::invalidPath,
                                               "a trajectory requires at least two path points"};
    if (path.points.size() > settings.maximumSamples)
        return NavigationTrajectoryBuildResult{
            {},
            NavigationTrajectoryBuildStatus::sampleBudgetExceeded,
            "trajectory source exceeds the sample budget"};
    for (const PathPoint& point : path.points)
        if (!point.position.finite() || !constraint.contains(point.position))
            return NavigationTrajectoryBuildResult{
                {},
                NavigationTrajectoryBuildStatus::invalidPath,
                "path point lies outside the trajectory constraint"};

    return std::nullopt;
}

// Same objective: C fixed arc checks and A adaptive samples, O((C+A) log A)
// sampling work/O(1) extra storage. Preferred-room oracle and callback costs
// remain separate; no new checks or numerical regrouping is introduced.
double quality(const NavigationTrajectory& curve,
               std::span<const ArcSample> samples,
               const TrajectoryConstraint& constraint,
               const NavigationTrajectorySettings& settings,
               const SmoothingSettings& smoothing) {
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
        for (const auto& knot : samples) {
            const float interval = (knot.distance - previousDistance) / 4;
            for (int part = 1; part <= 4; ++part) {
                const auto sample =
                    curve.sample(previousDistance + interval * static_cast<float>(part));
                if (!sample)
                    return std::numeric_limits<double>::infinity();
                const double squared =
                    static_cast<double>(sample->curvature) * static_cast<double>(sample->curvature);
                bendingIntegral += .5 * (squared + previousSquared) * static_cast<double>(interval);
                previousSquared = squared;
            }
            previousDistance = knot.distance;
        }
    }
    return length / scale + static_cast<double>(smoothing.curvatureWeight) * scale * bendingIntegral
           + static_cast<double>(smoothing.clearanceWeight) * length / scale * roomPenalty
                 / (checks + 1);
}

// For P spans, Q adaptive certificate work and S appended samples: O(P+Q+S)
// adapter/loop work; original output/scratch admission remains O(P+S). This
// extraction adds O(1) borrowed metadata. Certificate recursion, allocation,
// oracle/reentrancy and reclamation retain their existing separate contracts.
bool appendCertifiedCurve(const CurvePassInput& input, const CurvePassOutput& output) {
    const auto& points = input.points;
    const auto& tangents = input.tangents;
    const auto& boundaryRuns = input.boundaryRuns;
    const auto& candidates = input.candidates;
    const auto& settings = input.settings;
    const auto& smoothing = input.smoothing;
    const auto& constraint = input.constraint;
    auto& flattened = input.flattened;
    auto& geometricRefusalsOnly = input.geometricRefusalsOnly;
    auto& invalid = output.invalid;
    auto& failure = output.failure;
    bool allValid = true;
    for (std::size_t index = 0; index + 1 < points.size(); ++index) {
        const bool boundaryRun =
            (boundaryRuns[0] && index == 0) || (boundaryRuns[1] && index + 2 == points.size());
        const CurveSegment segment =
            CurveSegment{points[index],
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
        if (output.samples.size() + flattened.size() - 1 > settings.maximumSamples) {
            allValid = false;
            failure = NavigationTrajectoryBuildStatus::sampleBudgetExceeded;
            break;
        }
        output.segments.push_back(segment);
        for (std::size_t sampleIndex = 1; sampleIndex < flattened.size(); ++sampleIndex) {
            output.length +=
                distance(flattened[sampleIndex - 1].second, flattened[sampleIndex].second);
            output.samples.push_back({flattened[sampleIndex].second,
                                      flattened[sampleIndex].first,
                                      output.length,
                                      index});
        }
    }
    return allValid;
}

CandidateSelection selectNextCandidate(const CandidateSelectionInput& input,
                                       CurveCertificationCandidates& candidates) {
    if (candidates.refining()) {
        if (!input.geometricRefusalsOnly)
            return {CandidateStage::exhausted};
        if (input.constraint.stamp() != input.stamp)
            return {CandidateStage::invalidated,
                    "trajectory constraint changed before repaired certification"};
        return {candidates.selectRepaired() ? CandidateStage::certify : CandidateStage::exhausted};
    }
    if (input.repair == input.settings.maximumRepairIterations) {
        if (!input.refineUncertified || input.baseline || !input.geometricRefusalsOnly)
            return {CandidateStage::exhausted};
        if (input.constraint.stamp() != input.stamp)
            return {CandidateStage::invalidated,
                    "trajectory constraint changed before certification"};
        candidates.selectOriginal();
        return {CandidateStage::certify};
    }
    return {CandidateStage::repair};
}
} // namespace rgn::trajectory_detail::fitting
