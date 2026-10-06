#pragma once
#include <rgn/framework/memory/word_storage_contract.h>
namespace rgn::foundation_detail {
// Two admitted uint32 cells encode one uint64, low word first. The caller
// supplies a valid two-cell range and owns admission and synchronization.
// Pure value conversion: no aliasing, allocation, callback or charge.
struct UnsignedWordPair {
    template <WordStorageReadable View>
    static std::uint64_t read(const View& view, std::size_t start) noexcept {
        return std::uint64_t{view.read(start)} | (std::uint64_t{view.read(start + 1)} << 32);
    }
    template <WordStorageWritable View>
    static void write(const View& view, std::size_t start, std::uint64_t value) noexcept {
        view.write(start, static_cast<std::uint32_t>(value));
        view.write(start + 1, static_cast<std::uint32_t>(value >> 32));
    }
};
} // namespace rgn::foundation_detail
