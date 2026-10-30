#pragma once
#include <rgn/native_api.h>

namespace rgn::ffi_detail {
/// Populate only model-driven execution, forecast and coordination ports.
/// Borrow the caller's complete private table for this synchronous call. No
/// callbacks, allocations, retained state, version change or prefix publication;
/// the existing get-api owner validates and publishes the requested prefix.
void bindDrivenMotion(RgnNativeApi&) noexcept;
} // namespace rgn::ffi_detail
