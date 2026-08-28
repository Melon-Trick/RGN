#include <BeyondTheStars/Navigation/Pathfinding/Utils/NavigationPathPostProcessor.h>

#include <BeyondTheStars/Navigation/Volume/Volume.h>

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPath.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationPathTraversalCostCalculator.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationQueryFilter.h>
#include <BeyondTheStars/Navigation/Raycasting/NavigationRaycaster.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace beyond_the_stars {
namespace {

constexpr float comparisonEpsilon = 1.0e-5F;

Vec3 catmullRom(Vec3 p0, Vec3 p1, Vec3 p2, Vec3 p3, float t) noexcept {
    const float t2 = t * t;
    const float t3 = t2 * t;
    return (p1 * 2.0F + (p2 - p0) * t +
            (p0 * 2.0F - p1 * 5.0F + p2 * 4.0F - p3) * t2 +
            (-p0 + p1 * 3.0F - p2 * 3.0F + p3) * t3) * 0.5F;
}

float clearanceHorizon(const Volume& volume, const QueryOptions& options) noexcept {
    return std::max({options.traversal.preferredClearance, options.traversal.agentRadius,
                     volume.voxelSize() * 4.0F});
}

float transitionCost(const Volume& volume, Int3 from, Int3 to,
                     const QueryOptions& options) noexcept {
    float result{};
    if (options.policies.traversalCostCalculator) {
        result = options.policies.traversalCostCalculator->cost(volume, from, to);
    } else if (options.traversal.fixedTraversalCost > 0.0F) {
        result = options.traversal.fixedTraversalCost;
    } else {
        result = distance(volume.voxelCenter(from), volume.voxelCenter(to));
    }
    if (!std::isfinite(result) || result < 0.0F) {
        return std::numeric_limits<float>::infinity();
    }
    if (options.traversal.clearanceWeight <= 0.0F ||
        options.traversal.preferredClearance <= 0.0F) {
        return result;
    }
    const float available = volume.clearance(to, options.traversal.preferredClearance);
    const float deficit = std::clamp(
        (options.traversal.preferredClearance - available) /
            options.traversal.preferredClearance,
        0.0F, 1.0F);
    return result * (1.0F + options.traversal.clearanceWeight * deficit);
}

NavigationPathSegmentEvaluation evaluatePathRange(
    const std::vector<PathPoint>& points, std::size_t first, std::size_t last,
    const Volume& volume, const QueryOptions& options) {
    NavigationPathSegmentEvaluation result;
    result.valid = first <= last && last < points.size();
    result.minimumClearance = clearanceHorizon(volume, options);
    for (std::size_t index = first + 1; result.valid && index <= last; ++index) {
        const auto segment = NavigationPathPostProcessor::evaluateSegment(
            volume, points[index - 1].position, points[index].position, options);
        result.validationSamples += segment.validationSamples;
        result.valid = segment.valid;
        result.cost += segment.cost;
        result.minimumClearance =
            std::min(result.minimumClearance, segment.minimumClearance);
    }
    return result;
}

bool withinCost(float candidate, float replaced,
                const QueryOptions& options) noexcept {
    return std::isfinite(candidate) && std::isfinite(replaced) &&
           candidate <= replaced * (1.0F + options.postProcessing.postProcessCostTolerance) +
                            comparisonEpsilon;
}

void shortcutPath(Path& path, const Volume& volume,
                  const QueryOptions& options) {
    if (!options.postProcessing.shortcutPath || path.points.size() < 3) return;
    const std::vector<PathPoint> source = path.points;
    std::vector<float> prefixCost(source.size());
    for (std::size_t index = 1; index < source.size(); ++index) {
        const auto edge = NavigationPathPostProcessor::evaluateSegment(
            volume, source[index - 1].position, source[index].position, options);
        path.postProcess.validationSamples += edge.validationSamples;
        if (!edge.valid) return;
        prefixCost[index] = prefixCost[index - 1] + edge.cost;
    }

    std::vector<PathPoint> reduced;
    reduced.reserve(source.size());
    reduced.push_back(source.front());
    std::size_t anchor{};
    while (anchor + 1 < source.size()) {
        std::size_t selected = anchor + 1;
        for (std::size_t candidate = source.size() - 1;
             candidate > anchor + 1; --candidate) {
            ++path.postProcess.shortcutAttempts;
            const auto direct = NavigationPathPostProcessor::evaluateSegment(
                volume, source[anchor].position, source[candidate].position,
                options);
            path.postProcess.validationSamples += direct.validationSamples;
            const float replaced = prefixCost[candidate] - prefixCost[anchor];
            if (!direct.valid || !withinCost(direct.cost, replaced, options))
                continue;
            selected = candidate;
            ++path.postProcess.acceptedShortcuts;
            break;
        }
        reduced.push_back(source[selected]);
        anchor = selected;
    }
    path.points = std::move(reduced);
}

void smoothPath(Path& path, const Volume& volume,
                const QueryOptions& options) {
    if (options.postProcessing.smoothingSubdivisions == 0 || path.points.size() < 3) return;
    const auto subdivisions =
        std::min<std::uint32_t>(options.postProcessing.smoothingSubdivisions, 64);
    const std::vector<PathPoint> source = path.points;
    std::vector<PathPoint> smoothed;
    smoothed.reserve((source.size() - 1) * subdivisions + 1);
    smoothed.push_back(source.front());

    for (std::size_t index = 0; index + 1 < source.size(); ++index) {
        ++path.postProcess.smoothingAttempts;
        const Vec3 p0 = index == 0 ? source[index].position
                                   : source[index - 1].position;
        const Vec3 p1 = source[index].position;
        const Vec3 p2 = source[index + 1].position;
        const Vec3 p3 = index + 2 < source.size()
                            ? source[index + 2].position : p2;
        const auto original = NavigationPathPostProcessor::evaluateSegment(
            volume, p1, p2, options);
        path.postProcess.validationSamples += original.validationSamples;

        std::vector<PathPoint> candidate;
        candidate.reserve(subdivisions);
        Vec3 previous = p1;
        float candidateCost{};
        bool valid = original.valid;
        for (std::uint32_t step = 1; valid && step <= subdivisions; ++step) {
            const float t = static_cast<float>(step) /
                            static_cast<float>(subdivisions);
            const Vec3 point = catmullRom(p0, p1, p2, p3, t);
            const auto voxel = volume.worldToVoxel(point);
            if (!voxel) {
                valid = false;
                break;
            }
            const auto evaluation = NavigationPathPostProcessor::evaluateSegment(
                volume, previous, point, options);
            path.postProcess.validationSamples += evaluation.validationSamples;
            if (!evaluation.valid) {
                valid = false;
                break;
            }
            candidateCost += evaluation.cost;
            candidate.push_back(
                {point, source[index + 1].volume, *voxel});
            previous = point;
        }
        if (valid && withinCost(candidateCost, original.cost, options)) {
            smoothed.insert(smoothed.end(), candidate.begin(), candidate.end());
            ++path.postProcess.acceptedSmoothSegments;
        } else {
            smoothed.push_back(source[index + 1]);
        }
    }
    path.points = std::move(smoothed);
}

void buildCorridorAndTrajectory(Path& path, const Volume& volume,
                                const QueryOptions& options) {
    path.corridor.clear();
    if (path.points.empty()) return;
    const float horizon = clearanceHorizon(volume, options);
    const float requestedSpacing = options.postProcessing.corridorSampleSpacing > 0.0F
                                       ? options.postProcessing.corridorSampleSpacing
                                       : volume.voxelSize() * 0.5F;
    const float spacing = std::min(requestedSpacing, volume.voxelSize() * 0.5F);
    path.minimumClearance = horizon;

    const auto appendCorridorSample = [&](Vec3 point) {
        const auto voxel = volume.worldToVoxel(point);
        if (!voxel) return;
        const float clearance = volume.clearanceAt(point, horizon);
        path.minimumClearance = std::min(path.minimumClearance, clearance);
        if (!path.corridor.empty() && path.corridor.back().voxel == *voxel)
            return;
        path.corridor.push_back(
            {point, *voxel, std::max(0.0F, clearance - options.traversal.agentRadius),
             volume.id()});
    };

    appendCorridorSample(path.points.front().position);
    for (std::size_t index = 1; index < path.points.size(); ++index) {
        const Vec3 start = path.points[index - 1].position;
        const Vec3 end = path.points[index].position;
        const float length = distance(start, end);
        const auto samples = std::max<std::size_t>(
            1, static_cast<std::size_t>(std::ceil(length / spacing)));
        for (std::size_t sample = 1; sample <= samples; ++sample) {
            appendCorridorSample(lerp(
                start, end, static_cast<float>(sample) /
                                static_cast<float>(samples)));
        }
    }

    for (std::size_t index = 0; index < path.points.size(); ++index) {
        PathPoint& point = path.points[index];
        if (const auto coordinate = volume.worldToVoxel(point.position))
            point.voxel = *coordinate;
        const Vec3 previous = index == 0 ? point.position
                                         : path.points[index - 1].position;
        const Vec3 next = index + 1 == path.points.size()
                              ? point.position : path.points[index + 1].position;
        const Vec3 incoming = (point.position - previous).normalized();
        const Vec3 outgoing = (next - point.position).normalized();
        point.direction = index + 1 < path.points.size() ? outgoing : incoming;
        point.clearance = volume.clearanceAt(point.position, horizon);
        point.curvature = 0.0F;
        if (index > 0 && index + 1 < path.points.size()) {
            const float averageLength =
                0.5F * (distance(previous, point.position) +
                        distance(point.position, next));
            if (averageLength > comparisonEpsilon) {
                const float cosine = std::clamp(dot(incoming, outgoing),
                                                -1.0F, 1.0F);
                point.curvature = std::acos(cosine) / averageLength;
            }
        }
        float speed = options.trajectory.maximumSpeed;
        if (point.curvature > comparisonEpsilon) {
            speed = std::min(
                speed, std::sqrt(options.trajectory.maximumLateralAcceleration /
                                 point.curvature));
        }
        if (options.traversal.preferredClearance > options.traversal.agentRadius) {
            const float desiredRoom =
                options.traversal.preferredClearance - options.traversal.agentRadius;
            const float availableRoom =
                std::max(0.0F, point.clearance - options.traversal.agentRadius);
            speed *= std::clamp(availableRoom / desiredRoom, 0.1F, 1.0F);
        }
        point.recommendedSpeed = speed;
    }
}

} // namespace

NavigationPathSegmentEvaluation NavigationPathPostProcessor::evaluateSegment(
    const Volume& volume, Vec3 start, Vec3 end,
    const QueryOptions& options) {
    NavigationPathSegmentEvaluation result;
    result.minimumClearance = clearanceHorizon(volume, options);
    if (!start.finite() || !end.finite()) return result;
    const auto startVoxel = volume.worldToVoxel(start);
    const auto endVoxel = volume.worldToVoxel(end);
    if (!startVoxel || !endVoxel) return result;

    const float segmentLength = distance(start, end);
    if (segmentLength <= comparisonEpsilon) {
        result.validationSamples = 1;
        result.minimumClearance = volume.clearanceAt(
            start, result.minimumClearance);
        if (result.minimumClearance <= options.traversal.agentRadius) return result;
        result.valid = true;
        return result;
    }

    const RaycastHit hit = NavigationRaycaster::trace(
        volume, start, end, options.traversal.agentRadius, true);
    if (hit.blocked || hit.traversal.empty()) return result;

    const float spacing = volume.voxelSize() * 0.5F;
    const auto sampleCount = std::max<std::size_t>(
        1, static_cast<std::size_t>(std::ceil(segmentLength / spacing)));
    const float coverageMargin =
        0.5F * segmentLength / static_cast<float>(sampleCount);
    const float horizon = clearanceHorizon(volume, options);
    for (std::size_t sample = 0; sample <= sampleCount; ++sample) {
        const float alpha = static_cast<float>(sample) /
                            static_cast<float>(sampleCount);
        const Vec3 position = lerp(start, end, alpha);
        const auto coordinate = volume.worldToVoxel(position);
        ++result.validationSamples;
        if (!coordinate) return result;
        const float centerOffset = distance(
            position, volume.voxelCenter(*coordinate));
        const float centerBound = std::max(
            0.0F, volume.clearance(
                      *coordinate,
                      horizon + centerOffset + coverageMargin) - centerOffset);
        const float conservativeClearance = centerBound >
                options.traversal.agentRadius + coverageMargin
            ? centerBound - coverageMargin
            : std::max(
                  0.0F, volume.clearanceAt(
                            position, horizon + coverageMargin) -
                            coverageMargin);
        if (conservativeClearance <= options.traversal.agentRadius) return result;
        result.minimumClearance = std::min(
            result.minimumClearance, conservativeClearance);
    }

    if (hit.traversal.size() == 1) {
        result.cost = segmentLength;
    } else {
        for (std::size_t index = 1; index < hit.traversal.size(); ++index) {
            const Int3 from = hit.traversal[index - 1];
            const Int3 to = hit.traversal[index];
            if (options.policies.queryFilter &&
                !options.policies.queryFilter->allow(volume, from, to))
                return result;
            const float cost = transitionCost(volume, from, to, options);
            if (!std::isfinite(cost)) return result;
            result.cost += cost;
        }
    }
    result.valid = true;
    return result;
}

bool NavigationPathPostProcessor::validate(
    const Path& path, const Volume& volume, const QueryOptions& options,
    std::size_t* validationSamples) {
    if (path.points.empty()) return false;
    const auto evaluation = evaluatePathRange(
        path.points, 0, path.points.size() - 1, volume, options);
    if (validationSamples) *validationSamples += evaluation.validationSamples;
    return evaluation.valid;
}

bool NavigationPathPostProcessor::process(
    Path& path, const Volume& volume, const QueryOptions& options) {
    if (path.points.empty()) return false;
    const std::vector<PathPoint> raw = path.points;
    path.postProcess = {};
    path.postProcess.rawPointCount = raw.size();

    shortcutPath(path, volume, options);
    smoothPath(path, volume, options);
    if (!validate(path, volume, options,
                  &path.postProcess.validationSamples)) {
        path.points = raw;
        path.postProcess.revertedToRawPath = true;
        if (!validate(path, volume, options,
                      &path.postProcess.validationSamples))
            return false;
    }
    path.postProcess.finalPointCount = path.points.size();
    buildCorridorAndTrajectory(path, volume, options);
    path.length = pathLength(path);
    return true;
}

} // namespace beyond_the_stars
