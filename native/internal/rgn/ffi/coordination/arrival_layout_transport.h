#pragma once
#include <rgn/ffi/framework/transport/strided_structure_array.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>

#include <cstddef>
#include <optional>

namespace rgn::ffi_detail {
using ArrivalParticipantInput = StridedStructureArray<RgnArrivalLayoutParticipant>;
inline std::optional<NavigationArrivalLayoutParticipant>
readArrivalParticipant(const void* context, std::size_t index) noexcept {
    const auto* value = static_cast<const ArrivalParticipantInput*>(context)->at(index);
    if (!validStructure(value, sizeof(*value)))
        return std::nullopt;
    return NavigationArrivalLayoutParticipant{convert(value->start),
                                              convert(value->goal),
                                              convert(value->center_offset),
                                              value->radius,
                                              convert(value->up),
                                              value->arrival_tolerance,
                                              value->waypoint_tolerance};
}
} // namespace rgn::ffi_detail
