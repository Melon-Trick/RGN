#pragma once
#include <rgn/native_api.h>

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <type_traits>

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
/// Write a flat versioned record into an already validated output prefix.
/// Preserve the caller's capacity for reuse; future unknown bytes stay untouched.
/// The caller validates the minimum prefix and populates optional field groups
/// only when their entire contract fits. B=min(capacity,sizeof(Structure)) bytes
/// are copied in O(B) time, in addition to the O(sizeof(Structure)) argument
/// copy; O(sizeof(Structure)) parameter/stack storage is used;
/// no heap, callbacks, pointer ownership transfer or reclamation is performed.
template <typename Structure>
void writeStructurePrefix(Structure* output, Structure value) noexcept {
    static_assert(std::is_trivially_copyable_v<Structure>);
    const auto capacity = output->struct_size;
    value.struct_size = capacity;
    std::memcpy(output, &value, std::min<std::size_t>(capacity, sizeof(Structure)));
}

} // namespace rgn::ffi_detail
