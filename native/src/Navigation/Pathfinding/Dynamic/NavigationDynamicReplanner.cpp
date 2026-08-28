#include <BeyondTheStars/Navigation/Pathfinding/Dynamic/NavigationDynamicReplanner.h>

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPath.h>
#include <BeyondTheStars/Navigation/Raycasting/NavigationRaycaster.h>

#include <algorithm>
#include <limits>

namespace beyond_the_stars {
namespace {

std::size_t closestForwardPoint(const Path& path, Vec3 position) {
    std::size_t closest{};
    float best = std::numeric_limits<float>::infinity();
    for (std::size_t index = 0; index < path.points.size(); ++index) {
        const float candidate = distanceSquared(position, path.points[index].position);
        if (candidate < best) {
            best = candidate;
            closest = index;
        }
    }
    return closest;
}

bool validateSuffix(const Volume& volume, const Path& path, std::size_t first,
                    float radius, std::size_t budget, std::size_t& validated) {
    if (first >= path.points.size()) return false;
    const std::size_t last = std::min(path.points.size() - 1, first + budget);
    for (std::size_t index = first; index < last; ++index) {
        ++validated;
        if (!NavigationRaycaster::lineOfSight(
                volume, path.points[index].position,
                path.points[index + 1].position, radius))
            return false;
    }
    return last + 1 == path.points.size();
}

Path combineRepair(Path repair, const Path& original, std::size_t rejoin) {
    if (!repair.points.empty() && rejoin < original.points.size() &&
        distanceSquared(repair.points.back().position,
                        original.points[rejoin].position) < 1.0e-8F)
        ++rejoin;
    repair.points.insert(repair.points.end(),
                         original.points.begin() + static_cast<std::ptrdiff_t>(rejoin),
                         original.points.end());
    repair.cost = pathLength(repair);
    return repair;
}

bool validateCompletePath(const Volume& volume, const Path& path, float radius) {
    for (std::size_t index = 1; index < path.points.size(); ++index)
        if (!NavigationRaycaster::lineOfSight(
                volume, path.points[index - 1].position,
                path.points[index].position, radius))
            return false;
    return !path.points.empty();
}

} // namespace

NavigationReplanResult NavigationDynamicReplanner::repair(
    const Volume& volume, const Path& currentPath, Vec3 currentPosition,
    Vec3 goal, const QueryOptions& queryOptions,
    const NavigationReplanSettings& settings) const {
    NavigationReplanResult result;
    if (!settings.valid() || currentPath.points.empty() || !currentPosition.finite() ||
        !goal.finite()) {
        result.query = {PathStatus::invalidRequest, {}, "invalid dynamic replan request"};
        return result;
    }
    for (const PathPoint& point : currentPath.points)
        if (!point.position.finite()) {
            result.query = {PathStatus::invalidRequest, {}, "current path is non-finite"};
            return result;
        }

    const std::size_t cursor = closestForwardPoint(currentPath, currentPosition);
    bool currentValid = NavigationRaycaster::lineOfSight(
        volume, currentPosition, currentPath.points[cursor].position,
        queryOptions.agentRadius);
    if (currentValid) {
        ++result.validatedSegments;
        currentValid = validateSuffix(volume, currentPath, cursor,
                                      queryOptions.agentRadius,
                                      settings.maximumValidatedSegments,
                                      result.validatedSegments);
    }
    if (currentValid) {
        result.level = NavigationReplanLevel::localAvoidance;
        result.query = {PathStatus::success, currentPath, {}};
        return result;
    }

    if (settings.enablePartialReplan && currentPath.points.size() > 2) {
        const std::size_t finalCandidate = currentPath.points.size() - 1;
        std::size_t attempted{};
        for (std::size_t candidate = cursor + 1;
             candidate < finalCandidate && attempted < settings.maximumRepairCandidates;
             ++candidate, ++attempted) {
            std::size_t suffixValidated{};
            if (!validateSuffix(volume, currentPath, candidate,
                                queryOptions.agentRadius,
                                settings.maximumValidatedSegments,
                                suffixValidated)) {
                result.validatedSegments += suffixValidated;
                continue;
            }
            result.validatedSegments += suffixValidated;
            PathResult repaired = NavigationPathLibrary::findPath(
                volume, currentPosition, currentPath.points[candidate].position,
                queryOptions);
            if (!repaired) continue;
            repaired.path = combineRepair(std::move(repaired.path), currentPath, candidate);
            if (!validateCompletePath(volume, repaired.path, queryOptions.agentRadius))
                continue;
            repaired.path.volumeRevision = volume.revision();
            result.level = NavigationReplanLevel::partialReplan;
            result.rejoinPointIndex = candidate;
            result.query = std::move(repaired);
            return result;
        }
    }

    result.query = NavigationPathLibrary::findPath(
        volume, currentPosition, goal, queryOptions);
    if (result.query) {
        result.level = NavigationReplanLevel::fullReplan;
        return result;
    }
    result.level = NavigationReplanLevel::failed;
    return result;
}

} // namespace beyond_the_stars
