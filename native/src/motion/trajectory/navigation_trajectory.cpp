#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/motion/trajectory/smoothing.h>
#include <beyond_the_stars/motion/trajectory/smoothing_mode.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "beyond_the_stars/motion/trajectory/smoothing_settings.h"

namespace beyond_the_stars {
namespace {

constexpr float trajectoryEpsilon = 1.0e-6F;

struct CurveSegment {
    Vec3 start{};
    Vec3 end{};
    Vec3 startTangent{};
    Vec3 endTangent{};
    bool linear{};
};

struct ArcSample {
    Vec3 position{};
    float parameter{};
    float distance{};
    std::size_t segment{};
};

Vec3 evaluate(const CurveSegment& segment, float t) noexcept {
    if (segment.linear)
        return lerp(segment.start, segment.end, t);
    const float t2 = t * t;
    const float t3 = t2 * t;
    const float h10 = t3 - 2.0F * t2 + t;
    const float h01 = -2.0F * t3 + 3.0F * t2;
    const float h11 = t3 - t2;
    // Local displacement avoids cancellation of large world coordinates and preserves constant
    // axes exactly. In exact arithmetic this is the same Hermite polynomial (h00 + h01 = 1).
    return segment.start + (segment.end - segment.start) * h01 + segment.startTangent * h10
           + segment.endTangent * h11;
}

Vec3 derivative(const CurveSegment& segment, float t) noexcept {
    if (segment.linear)
        return segment.end - segment.start;
    const float t2 = t * t;
    return (segment.end - segment.start) * (6.0F * t - 6.0F * t2)
           + segment.startTangent * (3.0F * t2 - 4.0F * t + 1.0F)
           + segment.endTangent * (3.0F * t2 - 2.0F * t);
}

Vec3 secondDerivative(const CurveSegment& segment, float t) noexcept {
    if (segment.linear)
        return {};
    return (segment.end - segment.start) * (6.0F - 12.0F * t)
           + segment.startTangent * (6.0F * t - 4.0F) + segment.endTangent * (6.0F * t - 2.0F);
}

float pointSegmentDistance(Vec3 point, Vec3 start, Vec3 end) noexcept {
    const Vec3 edge = end - start;
    const float lengthSquared = edge.lengthSquared();
    if (lengthSquared <= trajectoryEpsilon)
        return distance(point, start);
    const float t = std::clamp(dot(point - start, edge) / lengthSquared, 0.0F, 1.0F);
    return distance(point, start + edge * t);
}

NavigationTrajectoryBuildStatus appendFlattened(const CurveSegment& segment,
                                                float t0,
                                                Vec3 p0,
                                                float t1,
                                                Vec3 p1,
                                                const NavigationTrajectorySettings& settings,
                                                const TrajectoryConstraint& constraint,
                                                std::vector<std::pair<float, Vec3>>& output) {
    if (output.size() >= settings.maximumSamples)
        return NavigationTrajectoryBuildStatus::sampleBudgetExceeded;
    const float middleT = (t0 + t1) * 0.5F;
    const Vec3 middle = evaluate(segment, middleT);
    // Restricted cubic Bezier controls bound the entire curve by their convex hull. Testing
    // only its midpoint misses S-curves whose opposite excursions cancel at t=0.5.
    const float tangentInterval = (t1 - t0) / 3.0F;
    const Vec3 control0 = p0 + derivative(segment, t0) * tangentInterval;
    const Vec3 control1 = p1 - derivative(segment, t1) * tangentInterval;
    const float deviation = segment.linear ? 0.F
                                           : std::max(pointSegmentDistance(control0, p0, p1),
                                                      pointSegmentDistance(control1, p0, p1));
    const bool flatEnough = deviation <= settings.maximumCurveDeviation
                            && distance(p0, p1) <= settings.maximumChordLength;
    if (flatEnough) {
        // A capsule is convex: containing the restricted Bezier controls contains the complete
        // cubic, including opposite S-curve excursions. Use this local hull bound, not the
        // configured worst case. Preserve body clearance and round positive inflation outward.
        const float radius = deviation > 0 ? std::nextafter(settings.agentRadius + deviation,
                                                            std::numeric_limits<float>::infinity())
                                           : settings.agentRadius;
        if (!std::isfinite(radius) || !constraint.permitsSegment(p0, p1, radius))
            return NavigationTrajectoryBuildStatus::noCollisionFreeCurve;
        output.emplace_back(t1, p1);
        return NavigationTrajectoryBuildStatus::success;
    }
    // There is no arbitrary depth at which precision silently degrades. Exhaustion of either
    // the caller's sample budget or representable parameter intervals is an explicit failure.
    if (middleT <= t0 || middleT >= t1)
        return NavigationTrajectoryBuildStatus::sampleBudgetExceeded;
    const auto first =
        appendFlattened(segment, t0, p0, middleT, middle, settings, constraint, output);
    if (first != NavigationTrajectoryBuildStatus::success)
        return first;
    return appendFlattened(segment, middleT, middle, t1, p1, settings, constraint, output);
}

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
    if (guards[0])
        points.insert(points.begin() + 1, lerp(points[0], points[1], .25F));
    if (guards[1])
        points.insert(points.end() - 1, lerp(points.back(), points[points.size() - 2], .25F));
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

NavigationTrajectoryBuildStatus validateAndFlatten(const CurveSegment& segment,
                                                   const TrajectoryConstraint& constraint,
                                                   const NavigationTrajectorySettings& settings,
                                                   std::vector<std::pair<float, Vec3>>& flattened) {
    flattened.clear();
    flattened.emplace_back(0.0F, segment.start);
    return appendFlattened(
        segment, 0.0F, segment.start, 1.0F, segment.end, settings, constraint, flattened);
}

} // namespace

struct NavigationTrajectory::Implementation {
    NavigationTrajectorySettings settings;
    SmoothingSettings smoothing;
    Path source;
    std::vector<CurveSegment> segments;
    std::vector<ArcSample> samples;
    float length{};
    TrajectoryConstraintStamp stamp;
};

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
        baseline = build(path, constraint, settings, rounded);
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
    auto implementation = std::make_unique<Implementation>();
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
    Path fittingPath;
    for (const auto point : points)
        fittingPath.points.push_back({point});
    std::vector<std::uint8_t> knotRepairAttempted(points.size(), 0);
    if (boundaryRuns[0])
        knotRepairAttempted[1] = 1;
    if (boundaryRuns[1])
        knotRepairAttempted[points.size() - 2] = 1;
    std::vector<float> tangentFactors(points.size(), 1.0F);
    std::vector<std::pair<float, Vec3>> flattened;
    NavigationTrajectoryBuildStatus failure = NavigationTrajectoryBuildStatus::noCollisionFreeCurve;

    for (std::size_t repair = 0; repair <= settings.maximumRepairIterations; ++repair) {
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
                tangents[index].second * tangentFactors[index],
                tangents[index + 1].first * tangentFactors[index + 1],
                boundaryRun || smoothingCurve(smoothing.mode) == SmoothingCurve::polyline};
            const auto status = validateAndFlatten(segment, constraint, settings, flattened);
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
        if (repair == settings.maximumRepairIterations)
            break;
        if (!smoothing.strategy && smoothingCurve(smoothing.mode) != SmoothingCurve::polyline
            && repairBoundaryKnots(fittingPath,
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

std::optional<NavigationTrajectorySample>
NavigationTrajectory::sample(float selectedDistance) const noexcept {
    if (!valid() || !std::isfinite(selectedDistance))
        return std::nullopt;
    selectedDistance = std::clamp(selectedDistance, 0.0F, implementation_->length);
    const auto upper = std::lower_bound(
        implementation_->samples.begin(),
        implementation_->samples.end(),
        selectedDistance,
        [](const ArcSample& sample, float value) { return sample.distance < value; });
    const std::size_t upperIndex =
        static_cast<std::size_t>(std::distance(implementation_->samples.begin(), upper));
    const std::size_t selectedUpper = std::min(upperIndex, implementation_->samples.size() - 1);
    const std::size_t lowerIndex = selectedUpper == 0 ? 0 : selectedUpper - 1;
    const ArcSample& lower = implementation_->samples[lowerIndex];
    const ArcSample& higher = implementation_->samples[selectedUpper];
    const float span = higher.distance - lower.distance;
    const float blend =
        span > trajectoryEpsilon ? (selectedDistance - lower.distance) / span : 0.0F;
    const std::size_t segmentIndex = std::min(higher.segment, implementation_->segments.size() - 1);
    const float parameter = lower.segment == higher.segment
                                ? std::lerp(lower.parameter, higher.parameter, blend)
                                : higher.parameter * blend;
    const CurveSegment& segment = implementation_->segments[segmentIndex];
    Vec3 tangent = derivative(segment, parameter);
    if (tangent.lengthSquared() <= trajectoryEpsilon)
        tangent = segment.end - segment.start;
    tangent = tangent.normalized();
    const Vec3 acceleration = secondDerivative(segment, parameter);
    const float speed = derivative(segment, parameter).length();
    const float curvature =
        speed > trajectoryEpsilon
            ? cross(derivative(segment, parameter), acceleration).length() / (speed * speed * speed)
            : 0.0F;
    NavigationTrajectorySample result{evaluate(segment, parameter),
                                      tangent,
                                      tangent,
                                      selectedDistance,
                                      implementation_->length > trajectoryEpsilon
                                          ? selectedDistance / implementation_->length
                                          : 0.0F,
                                      std::isfinite(curvature) ? curvature : 0.0F,
                                      segmentIndex};
    return result.valid() ? std::optional<NavigationTrajectorySample>{result} : std::nullopt;
}

std::optional<NavigationTrajectorySample>
NavigationTrajectory::sampleNormalized(float normalizedDistance) const noexcept {
    if (!valid() || !std::isfinite(normalizedDistance))
        return std::nullopt;
    return sample(std::clamp(normalizedDistance, 0.0F, 1.0F) * implementation_->length);
}

NavigationTrajectoryBuildStatus NavigationTrajectory::retarget(const Volume& volume,
                                                               Vec3 destination) {
    return retarget(VolumeTrajectoryConstraint(volume), destination);
}

NavigationTrajectoryBuildStatus
NavigationTrajectory::retarget(const TrajectoryConstraint& constraint, Vec3 destination) {
    if (!valid() || !destination.finite())
        return NavigationTrajectoryBuildStatus::invalidPath;
    Path candidate = implementation_->source;
    candidate.points.back().position = destination;
    auto rebuilt =
        build(candidate, constraint, implementation_->settings, implementation_->smoothing);
    if (!rebuilt)
        return rebuilt.status;
    *this = std::move(*rebuilt.trajectory);
    return NavigationTrajectoryBuildStatus::success;
}

} // namespace beyond_the_stars
