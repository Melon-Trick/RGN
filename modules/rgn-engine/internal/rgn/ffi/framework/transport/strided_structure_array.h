#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

namespace rgn::ffi_detail {
/// Borrowed array of extensible C records; validates arithmetic/alignment before indexing.
/// The caller promises readable storage for count records. No allocation or ownership transfer.
template <class Structure>
class StridedStructureArray final {
public:
    StridedStructureArray(const void* data, std::size_t count, std::size_t stride) noexcept
        : data_(static_cast<const std::byte*>(data)), count_(count), stride_(stride) {}
    [[nodiscard]] bool valid() const noexcept {
        if (!count_)
            return true;
        if (!data_ || stride_ < sizeof(Structure) || stride_ % alignof(Structure) != 0
            || reinterpret_cast<std::uintptr_t>(data_) % alignof(Structure) != 0
            || count_ - 1
                   > (std::numeric_limits<std::ptrdiff_t>::max() - sizeof(Structure)) / stride_)
            return false;
        const auto extent = (count_ - 1) * stride_ + sizeof(Structure);
        return extent <= std::numeric_limits<std::uintptr_t>::max()
                             - reinterpret_cast<std::uintptr_t>(data_);
    }
    [[nodiscard]] const Structure* at(std::size_t index) const noexcept {
        return valid() && index < count_
                   ? reinterpret_cast<const Structure*>(data_ + index * stride_)
                   : nullptr;
    }

private:
    const std::byte* data_{};
    std::size_t count_{}, stride_{};
};
} // namespace rgn::ffi_detail
