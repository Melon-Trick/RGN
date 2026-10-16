#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/strided_structure_array.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

namespace {
using Input = rgn::ffi_detail::StridedStructureArray<RgnArrivalLayoutParticipant>;
std::optional<rgn::NavigationArrivalLayoutParticipant> readParticipant(const void* context,
                                                                       std::size_t index) noexcept {
    const auto* value = static_cast<const Input*>(context)->at(index);
    if (!rgn::ffi_detail::validStructure(value, sizeof(*value)))
        return std::nullopt;
    return rgn::NavigationArrivalLayoutParticipant{rgn::ffi_detail::convert(value->start),
                                                   rgn::ffi_detail::convert(value->goal),
                                                   rgn::ffi_detail::convert(value->center_offset),
                                                   value->radius,
                                                   rgn::ffi_detail::convert(value->up),
                                                   value->arrival_tolerance,
                                                   value->waypoint_tolerance};
}
} // namespace
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_arrival_layout_propose(const RgnArrivalLayoutParticipant* participants,
                                      std::uint64_t count,
                                      std::uint64_t stride,
                                      std::uint64_t self,
                                      std::uint32_t algorithm,
                                      std::uint64_t option,
                                      std::uint64_t maximum_options,
                                      float margin,
                                      RgnArrivalLayoutResult* output) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!validStructure(output, sizeof(*output)) || count > std::numeric_limits<std::size_t>::max()
        || stride > std::numeric_limits<std::size_t>::max()
        || self > std::numeric_limits<std::size_t>::max()
        || option > std::numeric_limits<std::size_t>::max()
        || maximum_options > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid arrival layout transport");
    const Input input(
        participants, static_cast<std::size_t>(count), static_cast<std::size_t>(stride));
    if (!input.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid arrival participant stride");
    const auto result = proposeNavigationArrivalRegion(
        static_cast<NavigationArrivalLayoutAlgorithm>(algorithm),
        NavigationArrivalParticipants(&input, static_cast<std::size_t>(count), &readParticipant),
        static_cast<std::size_t>(self),
        static_cast<std::size_t>(option),
        static_cast<std::size_t>(maximum_options),
        margin);
    output->status = static_cast<std::uint32_t>(result.status);
    output->has_subset = result.subset.has_value();
    output->position = result.subset ? convert(result.subset->position) : RgnVec3{};
    output->tolerance = result.subset ? result.subset->tolerance : 0;
    return RGN_NAVIGATION_SUCCESS;
}
} // extern "C"
