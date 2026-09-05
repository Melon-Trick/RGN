#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_path.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_planner.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/pathfinding/dynamic/navigation_dynamic_replanner.h>
#include <beyond_the_stars/navigation/pathfinding/post_processing/navigation_path_post_processor.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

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

std::vector<bool> validSuffixes(const Volume& volume,
                                const Path& path,
                                std::size_t first,
                                const QueryOptions& options,
                                std::size_t budget,
                                std::size_t& validated) {
    std::vector<bool> result(path.points.size(), false);
    if (first >= path.points.size())
        return result;
    result.back() = true;
    const std::size_t earliest =
        path.points.size() - 1 > budget ? path.points.size() - 1 - budget : 0;
    for (std::size_t index = path.points.size() - 1; index > first && index > earliest; --index) {
        const auto segment = NavigationPathPostProcessor::evaluateSegment(
            volume, path.points[index - 1].position, path.points[index].position, options);
        ++validated;
        result[index - 1] = segment.valid && result[index];
    }
    return result;
}

Path combineRepair(Path repair, const Path& original, std::size_t rejoin) {
    if (!repair.points.empty() && rejoin < original.points.size()
        && distanceSquared(repair.points.back().position, original.points[rejoin].position)
               < 1.0e-8F)
        ++rejoin;
    repair.points.insert(repair.points.end(),
                         original.points.begin() + static_cast<std::ptrdiff_t>(rejoin),
                         original.points.end());
    repair.cost = pathLength(repair);
    return repair;
}

} // namespace

NavigationReplanResult
NavigationDynamicReplanner::repair(const Volume& volume,
                                   const Path& currentPath,
                                   Vec3 currentPosition,
                                   Vec3 goal,
                                   const QueryOptions& queryOptions,
                                   const NavigationReplanSettings& settings) const {
    NavigationReplanResult result;
    if (!settings.valid() || currentPath.points.empty() || !currentPosition.finite()
        || !goal.finite()) {
        result.query = {PathStatus::invalidRequest, {}, "invalid dynamic replan request"};
        return result;
    }
    if (!currentPath.discontinuities.empty() || !currentPath.topology.empty()) {
        result.query = {PathStatus::invalidRequest,
                        {},
                        "single-volume repair cannot rewrite provider corridors or actions"};
        return result;
    }
    for (const PathPoint& point : currentPath.points)
        if (!point.position.finite()) {
            result.query = {PathStatus::invalidRequest, {}, "current path is non-finite"};
            return result;
        }

    const std::size_t cursor = closestForwardPoint(currentPath, currentPosition);
    const auto connection = NavigationPathPostProcessor::evaluateSegment(
        volume, currentPosition, currentPath.points[cursor].position, queryOptions);
    ++result.validatedSegments;
    const std::vector<bool> suffixValid = validSuffixes(volume,
                                                        currentPath,
                                                        cursor,
                                                        queryOptions,
                                                        settings.maximumValidatedSegments,
                                                        result.validatedSegments);
    const bool currentValid = connection.valid && suffixValid[cursor];
    if (currentValid) {
        Path refreshed = currentPath;
        refreshed.points.erase(refreshed.points.begin(),
                               refreshed.points.begin() + static_cast<std::ptrdiff_t>(cursor));
        refreshed.points.front().position = currentPosition;
        if (!NavigationPathPostProcessor::process(refreshed, volume, queryOptions)) {
            result.query = {PathStatus::noPath, {}, "validated path could not be refreshed"};
            return result;
        }
        refreshed.volumeRevision = volume.revision();
        refreshed.volumeRevisions = {{volume.id(), volume.revision()}};
        result.level = NavigationReplanLevel::localAvoidance;
        result.reusedPathPoints = refreshed.points.size();
        result.query = {PathStatus::success, std::move(refreshed), {}};
        return result;
    }

    if (settings.enablePartialReplan && currentPath.points.size() > 2) {
        const std::size_t finalCandidate = currentPath.points.size() - 1;
        std::size_t attempted{};
        for (std::size_t candidate = cursor + 1;
             candidate < finalCandidate && attempted < settings.maximumRepairCandidates;
             ++candidate) {
            if (!suffixValid[candidate])
                continue;
            ++attempted;
            ++result.repairCandidatesEvaluated;
            PathResult repaired = NavigationPlanner::findPath(
                volume, currentPosition, currentPath.points[candidate].position, queryOptions);
            result.searchedNodes += repaired.path.expandedNodes;
            if (!repaired)
                continue;
            repaired.path = combineRepair(std::move(repaired.path), currentPath, candidate);
            if (!NavigationPathPostProcessor::process(repaired.path, volume, queryOptions))
                continue;
            repaired.path.volumeRevision = volume.revision();
            repaired.path.volumeRevisions = {{volume.id(), volume.revision()}};
            result.level = NavigationReplanLevel::partialReplan;
            result.rejoinPointIndex = candidate;
            result.reusedPathPoints = currentPath.points.size() - candidate;
            result.query = std::move(repaired);
            return result;
        }
    }

    result.query = NavigationPlanner::findPath(volume, currentPosition, goal, queryOptions);
    result.searchedNodes += result.query.path.expandedNodes;
    if (result.query) {
        result.level = NavigationReplanLevel::fullReplan;
        return result;
    }
    result.level = NavigationReplanLevel::failed;
    return result;
}

} // namespace beyond_the_stars
