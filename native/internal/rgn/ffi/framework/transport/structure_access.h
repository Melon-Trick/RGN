#pragma once
#include <rgn/native_api.h>

#include <cstddef>

namespace rgn::ffi_detail {
template <typename Structure>
[[nodiscard]] bool validStructure(const Structure* value, std::size_t minimumSize) noexcept {
    return value && value->struct_size >= minimumSize
           && value->struct_version == RGN_NATIVE_STRUCT_VERSION_1;
}

template <typename Structure>
[[nodiscard]] bool
hasField(const Structure* value, std::size_t offset, std::size_t fieldSize) noexcept {
    return value && offset <= value->struct_size && fieldSize <= value->struct_size - offset;
}

} // namespace rgn::ffi_detail
