#include <rgn/ffi/coordination/arrival_layout_transport.h>
#include <rgn/ffi/framework/execution/native_api_execution_control.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/strided_structure_array.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/native_api.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/coordination/navigation_arrival_placement.h>

#include <cstddef>
#include <cstdint>
#include <limits>

namespace {
void writeSubset(void* data, std::size_t index, rgn::NavigationArrivalSubset value) noexcept {
    auto& output = static_cast<RgnArrivalLayoutResult*>(data)[index];
    output.status = RGN_ARRIVAL_LAYOUT_SUCCESS;
    output.has_subset = 1;
    output.position = rgn::ffi_detail::convert(value.position);
    output.tolerance = value.tolerance;
}
} // namespace
extern "C" RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_arrival_placement_prepare(const RgnArrivalLayoutParticipant* participants,
                                         std::uint64_t count,
                                         std::uint64_t stride,
                                         std::uint32_t algorithm,
                                         std::uint64_t option,
                                         std::uint64_t maximum_options,
                                         float margin,
                                         std::uint64_t maximum_bytes,
                                         const RgnExecutionControl* control,
                                         RgnArrivalLayoutResult* subsets,
                                         std::uint64_t capacity,
                                         RgnArrivalPlacementInfo* info) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    constexpr auto limit = std::numeric_limits<std::size_t>::max();
    if (!validStructure(info, sizeof(*info)) || count > limit || stride > limit || option > limit
        || maximum_options > limit || maximum_bytes > limit || capacity > limit || capacity < count)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid arrival placement transport");
    const ArrivalParticipantInput input(
        participants, static_cast<std::size_t>(count), static_cast<std::size_t>(stride));
    const StridedStructureArray<RgnArrivalLayoutResult> output(
        subsets, static_cast<std::size_t>(count), sizeof(RgnArrivalLayoutResult));
    const auto execution = executionControl(control);
    if (!input.valid() || !output.valid() || !execution)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid arrival placement arrays/control");
    for (std::size_t i = 0; i < count; ++i)
        if (!validStructure(output.at(i), sizeof(RgnArrivalLayoutResult)))
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid arrival placement output record");
    return protect([&]() -> RgnNavigationStatus {
        RetainedMemoryBudget budget(static_cast<std::size_t>(maximum_bytes));
        const auto prepared = prepareNavigationArrivalPlacement(
            static_cast<NavigationArrivalPlacementAlgorithm>(algorithm),
            NavigationArrivalParticipants(
                &input, static_cast<std::size_t>(count), &readArrivalParticipant),
            {subsets, static_cast<std::size_t>(count), &writeSubset},
            static_cast<std::size_t>(option),
            static_cast<std::size_t>(maximum_options),
            margin,
            budget,
            *execution);
        info->status = static_cast<std::uint32_t>(prepared.status);
        info->peak_bytes = prepared.peakBytes;
        return RGN_NAVIGATION_SUCCESS;
    });
}
