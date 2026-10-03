#pragma once

#include <rgn/motion/control/reservation_departure_options.h>

#include <concepts>
#include <cstddef>
#include <optional>
#include <span>

namespace rgn::coordination_detail {
struct CbsConflict {
    std::size_t first{}, second{};
    bool operator==(const CbsConflict&) const = default;
};
// The options are borrowed for this call and cover context.count participants. A selector
// returns a pair with first < second whose conflict is certified by context.conflict, or
// no pair only after establishing that every pair is conflict-free. Oracle calls retain
// the context's work, cancellation and witness accounting; never approximate a certificate.
// Selection does not mutate options, domain constraints, objective or the search frontier.
// Static composition permits inlining the policy and oracle without callback allocations.
template <class Selector, class Context>
concept ReservationCbsConflictSelector =
    requires(const Selector& selector,
             Context& context,
             std::span<const motion_detail::ReservationDepartureOption> options) {
        { selector.select(context, options) } -> std::same_as<std::optional<CbsConflict>>;
    };
} // namespace rgn::coordination_detail
