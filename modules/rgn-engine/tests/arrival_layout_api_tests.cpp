#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>

using namespace rgn;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
std::array<NavigationArrivalLayoutParticipant, 4> participants() {
    std::array<NavigationArrivalLayoutParticipant, 4> result;
    for (std::size_t i = 0; i < result.size(); ++i) {
        const float at = static_cast<float>(i);
        result[i] = {{at, at * at, 0}, {8, 0, 0}, {}, .3F, {0, 0, 1}, 3, .25F};
    }
    return result;
}
RgnArrivalLayoutParticipant transport(const NavigationArrivalLayoutParticipant& source) {
    RgnArrivalLayoutParticipant result = RGN_ARRIVAL_LAYOUT_PARTICIPANT_INIT;
    result.start = {source.start.x, source.start.y, source.start.z};
    result.goal = {source.goal.x, source.goal.y, source.goal.z};
    result.center_offset = {source.centerOffset.x, source.centerOffset.y, source.centerOffset.z};
    result.radius = source.radius;
    result.up = {source.up.x, source.up.y, source.up.z};
    result.arrival_tolerance = source.arrivalTolerance;
    result.waypoint_tolerance = source.waypointTolerance;
    return result;
}
void parity() {
    const auto source = participants();
    std::array<RgnArrivalLayoutParticipant, 4> rows;
    for (std::size_t i = 0; i < rows.size(); ++i)
        rows[i] = transport(source[i]);
    RgnNativeApi api = RGN_NATIVE_API_INIT;
    require(rgn_native_get_api(RGN_NATIVE_ABI_VERSION_MAJOR, &api) == RGN_NAVIGATION_SUCCESS
                && api.arrival_layout_propose,
            "new operation is negotiated through appended dispatch");
    for (std::size_t i = 0; i < source.size(); ++i)
        for (const std::size_t option : {1U, 2U, 3U}) {
            const auto direct = proposeNavigationArrivalRegion(
                NavigationArrivalLayoutAlgorithm::tangentGrid,
                std::span<const NavigationArrivalLayoutParticipant>{source},
                i,
                option,
                4,
                .05F);
            RgnArrivalLayoutResult output = RGN_ARRIVAL_LAYOUT_RESULT_INIT;
            require(api.arrival_layout_propose(rows.data(),
                                               rows.size(),
                                               sizeof(rows[0]),
                                               i,
                                               RGN_ARRIVAL_LAYOUT_TANGENT_GRID,
                                               option,
                                               4,
                                               .05F,
                                               &output)
                        == RGN_NAVIGATION_SUCCESS,
                    "C dispatch accepts immutable records");
            require(direct.status == NavigationArrivalLayoutStatus::success && direct.subset
                        && output.status == RGN_ARRIVAL_LAYOUT_SUCCESS && output.has_subset
                        && direct.subset->position
                               == Vec3{output.position.x, output.position.y, output.position.z}
                        && direct.subset->tolerance == output.tolerance,
                    "C and C++ share every geometric result");
        }
}
struct Extended {
    RgnArrivalLayoutParticipant value;
    std::uint64_t canary;
};
void extendedRecords() {
    const auto source = participants();
    std::array<Extended, 4> rows;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        rows[i] = {transport(source[i]), UINT64_C(0x123456789abcdef0)};
        rows[i].value.struct_size = sizeof(Extended);
    }
    RgnArrivalLayoutResult output = RGN_ARRIVAL_LAYOUT_RESULT_INIT;
    require(rgn_navigation_arrival_layout_propose(&rows[0].value,
                                                  rows.size(),
                                                  sizeof(Extended),
                                                  0,
                                                  RGN_ARRIVAL_LAYOUT_TANGENT_GRID,
                                                  1,
                                                  4,
                                                  .05F,
                                                  &output)
                    == RGN_NAVIGATION_SUCCESS
                && output.status == RGN_ARRIVAL_LAYOUT_SUCCESS,
            "stride preserves extended record prefixes");
    for (const auto& row : rows)
        require(row.canary == UINT64_C(0x123456789abcdef0), "borrowed records stay unchanged");
    require(
        rgn_navigation_arrival_layout_propose(
            &rows[0].value, rows.size(), 1, 0, RGN_ARRIVAL_LAYOUT_TANGENT_GRID, 1, 4, .05F, &output)
            == RGN_NAVIGATION_INVALID_ARGUMENT,
        "small or unaligned stride is refused before reading");
    require(rgn_navigation_arrival_layout_propose(&rows[0].value,
                                                  std::numeric_limits<std::uint64_t>::max(),
                                                  sizeof(Extended),
                                                  0,
                                                  RGN_ARRIVAL_LAYOUT_TANGENT_GRID,
                                                  1,
                                                  4,
                                                  .05F,
                                                  &output)
                == RGN_NAVIGATION_INVALID_ARGUMENT,
            "record range overflow is refused before indexing");
    rows[1].value.struct_version = 0;
    require(rgn_navigation_arrival_layout_propose(&rows[0].value,
                                                  rows.size(),
                                                  sizeof(Extended),
                                                  0,
                                                  RGN_ARRIVAL_LAYOUT_TANGENT_GRID,
                                                  1,
                                                  4,
                                                  .05F,
                                                  &output)
                    == RGN_NAVIGATION_SUCCESS
                && output.status == RGN_ARRIVAL_LAYOUT_INVALID_INPUT,
            "unreadable group record refuses geometry");
}
void readerRefusals() {
    const auto source = participants();
    const NavigationArrivalParticipants reader(
        &source,
        source.size(),
        [](const void* data,
           std::size_t i) noexcept -> std::optional<NavigationArrivalLayoutParticipant> {
            if (i == 1)
                return std::nullopt;
            return (
                *static_cast<const std::array<NavigationArrivalLayoutParticipant, 4>*>(data))[i];
        });
    require(proposeNavigationArrivalRegion(
                NavigationArrivalLayoutAlgorithm::tangentGrid, reader, 0, 1, 4, .05F)
                    .status
                == NavigationArrivalLayoutStatus::invalidInput,
            "host reader failure is a geometric refusal");
    require(
        // Deliberately exercise an unknown public identity; fixed uint32_t underlying type.
        // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange)
        proposeNavigationArrivalRegion(static_cast<NavigationArrivalLayoutAlgorithm>(UINT32_MAX),
                                       std::span<const NavigationArrivalLayoutParticipant>{source},
                                       0,
                                       1,
                                       4,
                                       .05F)
                .status
            == NavigationArrivalLayoutStatus::unsupportedAlgorithm,
        "unknown algorithm never silently falls back");
}
} // namespace
int main() {
    try {
        parity();
        extendedRecords();
        readerRefusals();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
