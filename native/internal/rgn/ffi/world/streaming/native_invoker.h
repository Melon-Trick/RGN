#pragma once
#include <rgn/engine/streaming/navigation_residency.h>
#include <rgn/engine/streaming/navigation_streaming_system.h>
#include <rgn/ffi/framework/ownership/owned_operation.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>

#include <cstdint>

namespace rgn::ffi_detail {
template <class Handle>
RgnNavigationStatus configureResidency(Handle* stream, const RgnNavigationResidencySettings* in) {
    if (!validStructure(in, sizeof(*in)) || in->evict_under_pressure > 1)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid residency policy");
    const NavigationResidencySettings settings{in->prediction_seconds,
                                               in->retention_distance,
                                               in->rebuild_cost_weight,
                                               in->evict_under_pressure != 0};
    if (!settings.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid residency values");
    return ownedOperation(stream, [&](auto& value) {
        return value.configureResidency(settings) ? RGN_NAVIGATION_SUCCESS
                                                  : RGN_NAVIGATION_INVALID_ARGUMENT;
    });
}
template <class Handle>
RgnNavigationStatus
setResidencyHint(Handle* stream, uint64_t id, const RgnNavigationResidencyHint* in) {
    if (!validStructure(in, sizeof(*in)) || in->pinned > 1)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid residency hint");
    const NavigationResidencyHint hint{in->rebuild_cost_ms, in->pinned != 0};
    if (!hint.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid rebuild cost");
    return ownedOperation(stream, [&](auto& value) {
        return value.setResidencyHint(id, hint) ? RGN_NAVIGATION_SUCCESS
                                                : RGN_NAVIGATION_INVALID_ARGUMENT;
    });
}
template <class Handle>
RgnNavigationStatus setInvokerVelocity(Handle* stream, uint64_t id, const RgnVec3* velocity) {
    if (!velocity || !convert(*velocity).finite())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid invoker velocity");
    return ownedOperation(stream, [&](auto& value) {
        return value.setInvokerVelocity(id, convert(*velocity)) ? RGN_NAVIGATION_SUCCESS
                                                                : RGN_NAVIGATION_INVALID_ARGUMENT;
    });
}

inline RgnNavigationStatus residencyAccepted(bool value) {
    return value ? RGN_NAVIGATION_SUCCESS
                 : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "residency request rejected");
}
inline bool validInvoker(const RgnNavigationStreamingInvoker* in, bool addition) {
    return in && in->reserved == 0 && (addition ? in->id == 0 : in->id != 0)
           && NavigationInvoker{1, convert(in->position), in->load_radius, in->unload_radius}
                  .valid();
}
template <class Handle>
RgnNavigationStatus
addInvoker(Handle* stream, const RgnNavigationStreamingInvoker* in, uint64_t* out) {
    if (!out)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null invoker output");
    *out = 0;
    if (!validInvoker(in, true))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid invoker");
    return ownedOperation(stream, [&](auto& value) -> RgnNavigationStatus {
        const auto id = value.addInvoker(convert(in->position), in->load_radius, in->unload_radius);
        if (!id)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invoker rejected");
        *out = *id;
        return RGN_NAVIGATION_SUCCESS;
    });
}
template <class Handle>
RgnNavigationStatus updateInvoker(Handle* stream, const RgnNavigationStreamingInvoker* in) {
    if (!validInvoker(in, false))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid invoker");
    return ownedOperation(stream, [&](auto& value) {
        return residencyAccepted(value.updateInvoker(
            {in->id, convert(in->position), in->load_radius, in->unload_radius}));
    });
}
} // namespace rgn::ffi_detail
