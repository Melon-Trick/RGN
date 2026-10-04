#pragma once
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
namespace rgn::coordination_detail {
using ReservationDifferenceBound = std::int64_t;
// Borrowed synchronous mutable view of an admitted count-by-count difference
// matrix. Storage extents/indices are admitted; diagonal reads and writes are zero.
// The common kernel requires closed input and may mutate transient off-diagonal values.
// get/set retain the full int64 value. values() exposes only physical storage
// for the common maximum check, not a second logical ordering. No allocation,
// retained callback, work charge, clock or native algorithm belongs to a view.
template <class View>
concept ReservationDifferenceBoundsView =
    requires(const View& view, std::size_t from, std::size_t to, ReservationDifferenceBound value) {
        { view.get(from, to) } -> std::same_as<ReservationDifferenceBound>;
        { view.set(from, to, value) } -> std::same_as<void>;
        { view.values() } -> std::same_as<std::span<const ReservationDifferenceBound>>;
    };
// Pure storage extent and view construction. Empty extent rejects overflow;
// caller rejects count zero and admits bytes before allocating the PMR vector.
// Physical lexicographic order preserves logical row-major order when the
// canonical diagonal is zero. Layout owns no matrix or resource.
template <class Layout>
concept ReservationDifferenceBoundsLayout = requires(
    const Layout& layout, std::size_t count, std::span<ReservationDifferenceBound> values) {
    { layout.extent(count) } -> std::same_as<std::optional<std::size_t>>;
    requires ReservationDifferenceBoundsView<decltype(layout.view(values, count))>;
};
} // namespace rgn::coordination_detail
