#pragma once
#include <beyond_the_stars/engine/streaming/navigation_residency.h>
#include <beyond_the_stars/engine/streaming/navigation_streaming_system.h>
#include <beyond_the_stars/ffi/framework/ownership/owned_operation.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/native_api.h>

#include <cstdint>

namespace beyond_the_stars::ffi_detail {
template <class Handle>
BtsNavigationStatus configureResidency(Handle* stream, const BtsNavigationResidencySettings* in) {
    if (!validStructure(in, sizeof(*in)) || in->evict_under_pressure > 1)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid residency policy");
    const NavigationResidencySettings settings{in->prediction_seconds,
                                               in->retention_distance,
                                               in->rebuild_cost_weight,
                                               in->evict_under_pressure != 0};
    if (!settings.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid residency values");
    return ownedOperation(stream, [&](auto& value) {
        return value.configureResidency(settings) ? BTS_NAVIGATION_SUCCESS
                                                  : BTS_NAVIGATION_INVALID_ARGUMENT;
    });
}
template <class Handle>
BtsNavigationStatus
setResidencyHint(Handle* stream, uint64_t id, const BtsNavigationResidencyHint* in) {
    if (!validStructure(in, sizeof(*in)) || in->pinned > 1)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid residency hint");
    const NavigationResidencyHint hint{in->rebuild_cost_ms, in->pinned != 0};
    if (!hint.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid rebuild cost");
    return ownedOperation(stream, [&](auto& value) {
        return value.setResidencyHint(id, hint) ? BTS_NAVIGATION_SUCCESS
                                                : BTS_NAVIGATION_INVALID_ARGUMENT;
    });
}
template <class Handle>
BtsNavigationStatus setInvokerVelocity(Handle* stream, uint64_t id, const BtsVec3* velocity) {
    if (!velocity || !convert(*velocity).finite())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid invoker velocity");
    return ownedOperation(stream, [&](auto& value) {
        return value.setInvokerVelocity(id, convert(*velocity)) ? BTS_NAVIGATION_SUCCESS
                                                                : BTS_NAVIGATION_INVALID_ARGUMENT;
    });
}

inline BtsNavigationStatus residencyAccepted(bool value) {
    return value ? BTS_NAVIGATION_SUCCESS
                 : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "residency request rejected");
}
inline bool validInvoker(const BtsNavigationStreamingInvoker* in, bool addition) {
    return in && in->reserved == 0 && (addition ? in->id == 0 : in->id != 0)
           && NavigationInvoker{1, convert(in->position), in->load_radius, in->unload_radius}
                  .valid();
}
template <class Handle>
BtsNavigationStatus
addInvoker(Handle* stream, const BtsNavigationStreamingInvoker* in, uint64_t* out) {
    if (!out)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null invoker output");
    *out = 0;
    if (!validInvoker(in, true))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid invoker");
    return ownedOperation(stream, [&](auto& value) -> BtsNavigationStatus {
        const auto id = value.addInvoker(convert(in->position), in->load_radius, in->unload_radius);
        if (!id)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invoker rejected");
        *out = *id;
        return BTS_NAVIGATION_SUCCESS;
    });
}
template <class Handle>
BtsNavigationStatus updateInvoker(Handle* stream, const BtsNavigationStreamingInvoker* in) {
    if (!validInvoker(in, false))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid invoker");
    return ownedOperation(stream, [&](auto& value) {
        return residencyAccepted(value.updateInvoker(
            {in->id, convert(in->position), in->load_radius, in->unload_radius}));
    });
}
} // namespace beyond_the_stars::ffi_detail
