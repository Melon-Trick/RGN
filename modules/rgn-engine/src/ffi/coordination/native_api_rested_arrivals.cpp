#include <rgn/ffi/coordination/arrival_layout_transport.h>
#include <rgn/ffi/framework/execution/native_api_execution_control.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/strided_structure_array.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/native_api.h>
#include <rgn/planning/coordination/navigation_rested_arrivals.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

namespace {
using Input = rgn::ffi_detail::StridedStructureArray<RgnRestedArrivalParticipant>;
std::optional<rgn::NavigationRestedArrivalParticipant> readParticipant(const void* data,
                                                                       std::size_t index) noexcept {
    const auto* value = static_cast<const Input*>(data)->at(index);
    if (!rgn::ffi_detail::validStructure(value, sizeof(*value)) || value->pending > 1
        || value->allow_retarget > 1)
        return std::nullopt;
    using rgn::ffi_detail::convert;
    return rgn::NavigationRestedArrivalParticipant{
        convert(value->position),
        convert(value->velocity),
        convert(value->acceleration),
        {convert(value->requested_goal), value->requested_tolerance},
        value->execution_tolerance,
        value->pending != 0,
        value->allow_retarget != 0};
}
} // namespace
extern "C" RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_rested_arrivals_propose(const RgnRestedArrivalParticipant* participants,
                                       std::uint64_t count,
                                       std::uint64_t stride,
                                       std::uint64_t maximum_participants,
                                       std::uint64_t maximum_bytes,
                                       const RgnExecutionControl* control,
                                       RgnArrivalLayoutResult* subsets,
                                       std::uint64_t capacity,
                                       RgnRestedArrivalInfo* info) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    constexpr auto limit = std::numeric_limits<std::size_t>::max();
    if (!validStructure(info, sizeof(*info)) || count > limit || stride > limit
        || maximum_participants > limit || maximum_bytes > limit || capacity > limit
        || capacity < count)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid rested arrival transport");
    const Input input(
        participants, static_cast<std::size_t>(count), static_cast<std::size_t>(stride));
    const StridedStructureArray<RgnArrivalLayoutResult> output(
        subsets, static_cast<std::size_t>(count), sizeof(RgnArrivalLayoutResult));
    const auto execution = executionControl(control);
    if (!input.valid() || !output.valid() || !execution)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid rested arrival arrays/control");
    for (std::size_t i = 0; i < count; ++i)
        if (!validStructure(output.at(i), sizeof(RgnArrivalLayoutResult)))
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid rested arrival output record");
    return protect([&]() -> RgnNavigationStatus {
        RetainedMemoryBudget budget(static_cast<std::size_t>(maximum_bytes));
        const auto result = proposeNavigationRestedArrivals(
            {&input, static_cast<std::size_t>(count), &readParticipant},
            {subsets, static_cast<std::size_t>(count), &writeArrivalSubset},
            static_cast<std::size_t>(maximum_participants),
            budget,
            *execution);
        info->status = static_cast<std::uint32_t>(result.status);
        info->proposed = result.proposed;
        info->peak_bytes = result.peakBytes;
        return RGN_NAVIGATION_SUCCESS;
    });
}
