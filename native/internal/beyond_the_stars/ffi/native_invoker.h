#pragma once
#include <beyond_the_stars/engine/streaming/navigation_streaming_system.h>
#include <beyond_the_stars/ffi/owned_operation.h>

namespace beyond_the_stars::ffi_detail {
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
