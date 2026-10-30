#pragma once
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <type_traits>
namespace rgn::foundation_detail {
// Borrowed synchronous uint32 cells, not byte aliases or ownership. The owner
// pins admitted storage throughout all uses. Access indices must lie in size().
// Prefix requests outside capacity return absent without arithmetic/allocation.
// Read/write/prefix retain no callback, charge no work and allocate no memory.
// Clients own initialization, interpretation, synchronization and admission;
// views do not provide certificates, query identity or lifecycle extension.
template <class View>
concept WordStorageReadable = requires(const View& view, std::size_t index) {
    { view.size() } noexcept -> std::same_as<std::size_t>;
    { view.read(index) } noexcept -> std::same_as<std::uint32_t>;
    { view.prefix(index) } noexcept -> std::same_as<std::optional<std::remove_cvref_t<View>>>;
};
template <class View>
concept WordStorageWritable =
    WordStorageReadable<View> && requires(const View& view, std::size_t index, std::uint32_t word) {
        { view.write(index, word) } noexcept -> std::same_as<void>;
    };
} // namespace rgn::foundation_detail
