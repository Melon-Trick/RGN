#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/native_api_engine_shared.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/actions/native_api_action_shared.h>
#include <rgn/ffi/motion/host_trajectory_constraint.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_action.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <utility>

namespace rgn::ffi_detail {
namespace {
std::optional<NavigationConnection> convertConnection(const RgnNavigationConnection* connection) {
    if (!validStructure(connection, navigationConnectionSize)
        || connection->guide_point_count > std::numeric_limits<std::size_t>::max()
        || (connection->guide_point_count != 0 && !connection->guide_points))
        return std::nullopt;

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
    auto constraint =
        readActionConstraint(*connection,
                             std::span{connection->guide_points,
                                       static_cast<std::size_t>(connection->guide_point_count)});
    if (!constraint)
        return std::nullopt;
    converted.constraint = std::move(*constraint);
    return converted.valid() ? std::optional{std::move(converted)} : std::nullopt;
}

} // namespace
} // namespace rgn::ffi_detail

extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_connect_regions(
    RgnNavigationEngine* engine, const RgnNavigationConnection* connection, uint64_t* output_link) {
    using namespace rgn::ffi_detail;
    if (!output_link)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output engine link is null");
    *output_link = 0;
    if (!engine || !engine->value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid navigation engine");
    return protect([&]() -> RgnNavigationStatus {
        const auto converted = convertConnection(connection);
        if (!converted)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid navigation connection");
        const auto link = engine->value->connectRegions(*converted);
        if (!link)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                        "connection endpoints or engine regions were rejected");
        *output_link = *link;
        return RGN_NAVIGATION_SUCCESS;
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_connect_guided_regions(RgnNavigationEngine* engine,
                                             const RgnNavigationConnection* connection,
                                             const RgnTrajectoryConstraint* collision,
                                             float agent_radius,
                                             uint64_t* output_link) {
    using namespace rgn::ffi_detail;
    if (!output_link)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output engine link is null");
    *output_link = 0;
    if (!engine || !engine->value || !validConstraint(collision))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine or collision callbacks");
    return protect([&]() -> RgnNavigationStatus {
        const auto converted = convertConnection(connection);
        if (!converted)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid navigation connection");
        const HostTrajectoryConstraint oracle(*collision);
        const auto link = engine->value->connectGuidedRegions(*converted, oracle, agent_radius);
        if (!link)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                        "guided rail or collision snapshot rejected");
        *output_link = *link;
        return RGN_NAVIGATION_SUCCESS;
    });
}
} // extern "C"
