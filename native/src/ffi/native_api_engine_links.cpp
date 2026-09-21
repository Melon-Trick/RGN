#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/ffi/host_trajectory_constraint.h>
#include <beyond_the_stars/ffi/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <utility>

namespace beyond_the_stars::ffi_detail {
namespace {
std::optional<NavigationConnection> convertConnection(const BtsNavigationConnection* connection) {
    if (!validStructure(connection, navigationConnectionSize)
        || connection->guide_point_count > std::numeric_limits<std::size_t>::max()
        || (connection->guide_point_count != 0 && !connection->guide_points))
        return std::nullopt;

    NavigationTransitionMotion motion = NavigationTransitionMotion::unconstrained;
    switch (connection->motion) {
        case BTS_NAVIGATION_TRANSITION_UNCONSTRAINED:
            motion = NavigationTransitionMotion::unconstrained;
            break;
        case BTS_NAVIGATION_TRANSITION_BALLISTIC:
            motion = NavigationTransitionMotion::ballistic;
            break;
        case BTS_NAVIGATION_TRANSITION_GUIDED:
            motion = NavigationTransitionMotion::guided;
            break;
        default:
            return std::nullopt;
    }

    NavigationConnection converted;
    converted.from = regionHandle(connection->from_region);
    converted.to = regionHandle(connection->to_region);
    converted.entry = convert(connection->entry);
    converted.exit = convert(connection->exit);
    converted.action = NavAction::fromValue(connection->action);
    converted.traversalCost = connection->traversal_cost;
    converted.bidirectional = connection->bidirectional != 0;
    converted.enabled = connection->enabled != 0;
    converted.userData = connection->user_data;
    converted.constraint.motion = motion;
    converted.constraint.entryDirection = convert(connection->entry_direction);
    converted.constraint.exitDirection = convert(connection->exit_direction);
    converted.constraint.directionToleranceRadians = connection->direction_tolerance_radians;
    converted.constraint.minimumSpeed = connection->minimum_speed;
    converted.constraint.maximumSpeed = connection->maximum_speed;
    converted.constraint.duration = connection->duration;
    converted.constraint.gravity = convert(connection->gravity);
    converted.constraint.guidePoints.reserve(
        static_cast<std::size_t>(connection->guide_point_count));
    for (std::size_t index = 0; index < static_cast<std::size_t>(connection->guide_point_count);
         ++index)
        converted.constraint.guidePoints.push_back(convert(connection->guide_points[index]));
    return converted.valid() ? std::optional{std::move(converted)} : std::nullopt;
}

} // namespace
} // namespace beyond_the_stars::ffi_detail

extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_connect_regions(
    BtsNavigationEngine* engine, const BtsNavigationConnection* connection, uint64_t* output_link) {
    using namespace beyond_the_stars::ffi_detail;
    if (!output_link)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output engine link is null");
    *output_link = 0;
    if (!engine || !engine->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid navigation engine");
    return protect([&]() -> BtsNavigationStatus {
        const auto converted = convertConnection(connection);
        if (!converted)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid navigation connection");
        const auto link = engine->value->connectRegions(*converted);
        if (!link)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                        "connection endpoints or engine regions were rejected");
        *output_link = *link;
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_connect_guided_regions(BtsNavigationEngine* engine,
                                             const BtsNavigationConnection* connection,
                                             const BtsTrajectoryConstraint* collision,
                                             float agent_radius,
                                             uint64_t* output_link) {
    using namespace beyond_the_stars::ffi_detail;
    if (!output_link)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output engine link is null");
    *output_link = 0;
    if (!engine || !engine->value || !validConstraint(collision))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine or collision callbacks");
    return protect([&]() -> BtsNavigationStatus {
        const auto converted = convertConnection(connection);
        if (!converted)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid navigation connection");
        const HostTrajectoryConstraint oracle(*collision);
        const auto link = engine->value->connectGuidedRegions(*converted, oracle, agent_radius);
        if (!link)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                        "guided rail or collision snapshot rejected");
        *output_link = *link;
        return BTS_NAVIGATION_SUCCESS;
    });
}
} // extern "C"
