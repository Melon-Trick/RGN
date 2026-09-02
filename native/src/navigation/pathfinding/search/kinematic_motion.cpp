#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/post_processing/navigation_path_post_processor.h>
#include <beyond_the_stars/navigation/pathfinding/search/hierarchy_corridor.h>
#include <beyond_the_stars/navigation/pathfinding/search/kinematic_motion.h>
#include <beyond_the_stars/navigation/pathfinding/search/kinematic_state.h>
// NOLINTNEXTLINE(misc-include-cleaner): completes the query filter invoked below.
#include <beyond_the_stars/navigation/pathfinding/search/navigation_query_filter.h>
#include <beyond_the_stars/navigation/pathfinding/search/path_query.h>
#include <beyond_the_stars/navigation/pathfinding/search/search_cost.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <algorithm>
#include <cmath>
#include <optional>

namespace beyond_the_stars::pathfinding_detail {
namespace {

constexpr float comparisonTolerance = 1.0e-5F;

[[nodiscard]] Vec3 movementDirection(Int3 offset) noexcept {
    return Vec3{
        static_cast<float>(offset.x), static_cast<float>(offset.y), static_cast<float>(offset.z)}
        .normalized();
}

} // namespace

std::optional<KinematicTransition> evaluateKinematicTransition(const PreparedPathQuery& query,
                                                               const KinematicState& current,
                                                               Int3 neighbour) {
    if (!withinHierarchyCorridor(query, neighbour))
        return std::nullopt;
    if (query.options.policies.queryFilter
        && !query.options.policies.queryFilter->allow(query.volume, current.coordinate, neighbour))
        return std::nullopt;

    const Int3 offset = neighbour - current.coordinate;
    const Vec3 movement = movementDirection(offset);
    const float pitch = std::asin(std::clamp(std::abs(movement.z), 0.0F, 1.0F));
    if (pitch > query.options.kinematic.maximumPitchRadians + comparisonTolerance)
        return std::nullopt;

    const Vec3 facing = directionForHeading(current.heading);
    const float alignment = std::clamp(dot(facing, movement), -1.0F, 1.0F);
    const float forwardAngle = std::acos(alignment);
    const float reverseAngle = std::acos(-alignment);
    const float stepDistance =
        distance(query.volume.voxelCenter(current.coordinate), query.volume.voxelCenter(neighbour));
    const float radiusLimitedTurn =
        query.options.kinematic.minimumTurningRadius > 0.0F
            ? stepDistance / query.options.kinematic.minimumTurningRadius
            : math::pi;
    const float maximumTurn =
        std::min(radiusLimitedTurn, query.options.kinematic.maximumTurnRadiansPerStep);
    const bool movingForward = forwardAngle <= maximumTurn + comparisonTolerance;
    const bool movingInReverse = !movingForward && query.options.kinematic.allowReverse
                                 && reverseAngle <= maximumTurn + comparisonTolerance;
    if (!movingForward && !movingInReverse)
        return std::nullopt;

    const auto segment =
        NavigationPathPostProcessor::evaluateSegment(query.volume,
                                                     query.volume.voxelCenter(current.coordinate),
                                                     query.volume.voxelCenter(neighbour),
                                                     query.options);
    if (!segment.valid)
        return std::nullopt;

    const auto nextHeading = movingInReverse
                                 ? kinematicHeadingForOffset({-offset.x, -offset.y, -offset.z})
                                 : kinematicHeadingForOffset(offset);
    if (!nextHeading)
        return std::nullopt;
    const float turnPenalty = 1.0F + 0.25F * (movingForward ? forwardAngle : reverseAngle);
    const float directionPenalty =
        movingInReverse ? query.options.kinematic.reverseCostMultiplier : 1.0F;
    const float verticalPenalty =
        1.0F
        + (query.options.kinematic.verticalMovementCostMultiplier - 1.0F) * std::abs(movement.z);

    return KinematicTransition{{neighbour, *nextHeading},
                               transitionCost(query, current.coordinate, neighbour) * turnPenalty
                                   * directionPenalty * verticalPenalty};
}

} // namespace beyond_the_stars::pathfinding_detail
