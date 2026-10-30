#pragma once
#include <rgn/native_api.h>
namespace rgn::ffi_detail {
/// Populate only provider metadata, estimates and retained-constraint ABI ports.
/// The caller owns the complete table and its version/prefix publication.
void bindProviderServices(RgnNativeApi&) noexcept;
} // namespace rgn::ffi_detail
