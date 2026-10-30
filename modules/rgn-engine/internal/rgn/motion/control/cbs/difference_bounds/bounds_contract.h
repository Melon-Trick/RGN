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
// get/set use int64 arithmetic without losing any admitted [-maximum,maximum] value.
// Storage width is certified once before allocation; values() exposes physical storage
// for the common maximum check, not a second logical ordering. No allocation,
// retained callback, work charge, clock or native algorithm belongs to a view.
// Borrowed read facet; mutable views may satisfy it during common orchestration.
// Layout.readView returns a snapshot with no set/mutable storage and shares
// the indexing kernel with its transient mutable view.
template <class View>
concept ReservationDifferenceBoundsReadView =
    std::signed_integral<typename View::Storage>
    && sizeof(typename View::Storage) <= sizeof(ReservationDifferenceBound)
    && requires(const View& view, std::size_t from, std::size_t to) {
           { view.get(from, to) } -> std::same_as<ReservationDifferenceBound>;
           { view.values() } -> std::same_as<std::span<const typename View::Storage>>;
       };
template <class View>
concept ReservationDifferenceBoundsView =
    std::signed_integral<typename View::Storage>
    && sizeof(typename View::Storage) <= sizeof(ReservationDifferenceBound)
    && requires(
        const View& view, std::size_t from, std::size_t to, ReservationDifferenceBound value) {
           { view.get(from, to) } -> std::same_as<ReservationDifferenceBound>;
           { view.set(from, to, value) } -> std::same_as<void>;
           { view.values() } -> std::same_as<std::span<const typename View::Storage>>;
       };
// Synchronous propagation over a closed matrix and finite monotone unary
// departure sets. tick reads the current departure; successful raise installs
// the least admitted departure >= its request, or refuses. Each inspected
// difference edge is charged through expand. Callbacks/storage stay borrowed;
// failure may change transient ticks but never publishes a schedule.
template <class Policy, class View, class Tick, class Raise, class Expand>
concept ReservationDifferenceDeparturePropagation =
    ReservationDifferenceBoundsReadView<View>
    && requires(const Policy& policy,
                View bounds,
                std::size_t count,
                ReservationDifferenceBound maximum,
                const Tick& tick,
                const Raise& raise,
                const Expand& expand) {
           { tick(count) } -> std::same_as<std::size_t>;
           { raise(count, count) } -> std::same_as<bool>;
           { expand() } -> std::same_as<void>;
           { policy(bounds, count, maximum, tick, raise, expand) } -> std::same_as<bool>;
       };
// Pure storage extent and view construction. Empty extent rejects overflow;
// caller rejects count zero and admits bytes before allocating the PMR vector.
// Physical lexicographic order preserves logical row-major order when the
// canonical diagonal is zero. Layout owns no matrix or resource.
template <class Layout>
concept ReservationDifferenceBoundsLayout =
    requires(const Layout& layout, std::size_t count, std::span<typename Layout::Storage> values) {
        { layout.supports(count) } -> std::same_as<bool>;
        { layout.extent(count) } -> std::same_as<std::optional<std::size_t>>;
        requires ReservationDifferenceBoundsView<decltype(layout.view(values, count))>;
    };
} // namespace rgn::coordination_detail

namespace rgn::coordination_detail {
template <class Layout>
concept ReservationDifferenceBoundsReadableLayout =
    ReservationDifferenceBoundsLayout<Layout>
    && requires(
        const Layout& layout, std::span<const typename Layout::Storage> values, std::size_t count) {
           requires ReservationDifferenceBoundsReadView<decltype(layout.readView(values, count))>;
       };
} // namespace rgn::coordination_detail
