#pragma once

#include <rgn/planning/incremental/compute/batch_types.h>

namespace rgn::incremental_detail {
/// Structural sentinel shared by graph-independent frontier and search policies.
inline constexpr auto noSearchFocus = compute_detail::absent;
/// Stored priority of the shared LPA*/D* frontier. Order estimate, then exact
/// cost-to-go and hops; the owning heap breaks equal keys by immutable node ID.
/// Pure value, no ownership, allocation or configuration. NaN never certifies
/// equality. Equal estimates alone cannot certify unchanged queue order.
struct FrontierKey {
    double estimate{};
    compute_detail::Score value;
    auto operator<=>(const FrontierKey&) const = default;
};

/// A fresh complete key has already been computed with the current focus/offset.
/// An unqueued node requires insertion. For an existing node, equal complete
/// keys preserve its order in the valid indexed heap; only then is repair a no-op.
/// Does not mutate, retain or inspect solver state, or suppress key calculation.
[[nodiscard]] inline bool
frontierNeedsRepair(bool queued, const FrontierKey& retained, const FrontierKey& fresh) noexcept {
    return !queued || retained != fresh;
}
} // namespace rgn::incremental_detail
