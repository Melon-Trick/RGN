#pragma once

#include <rgn/native_api.h>

namespace rgn::ffi_detail {
/// Binds the cohort transport as one feature; old dispatch-prefix copying stays in abi.
void bindStationaryCohort(RgnNativeApi&) noexcept;
} // namespace rgn::ffi_detail
