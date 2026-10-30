#pragma once
#include <rgn/motion/control/cbs/difference_bounds/bounds_contract.h>

#include <algorithm>
#include <cstddef>
#include <optional>

namespace rgn::coordination_detail {
// A closed max-plus matrix is idempotent: a full sweep with exact raises reaches
// its least envelope, regardless of participant order. Only a unary jump beyond
// the requested envelope introduces a new seed needing another sweep. Keep the
// full charged sweep for those jumps; no extra scratch, cache or queue is owned.
struct ReservationClosedDeparturePropagation {
    template <ReservationDifferenceBoundsReadView View, class Tick, class Raise, class Expand>
    bool operator()(View bounds,
                    std::size_t count,
                    ReservationDifferenceBound maximum,
                    const Tick& tick,
                    const Raise& raise,
                    const Expand& expand) const {
        for (const auto bound : bounds.values())
            if (bound > maximum)
                return false;
        bool jumped = true;
        while (jumped) {
            jumped = false;
            for (std::size_t to = 0; to < count; ++to) {
                const auto result = enforce(bounds, count, maximum, to, tick, raise, expand);
                if (!result)
                    return false;
                jumped = jumped || *result;
            }
        }
        return true;
    }

private:
    template <class View, class Tick, class Raise, class Expand>
    static std::optional<bool> enforce(View bounds,
                                       std::size_t count,
                                       ReservationDifferenceBound maximum,
                                       std::size_t to,
                                       const Tick& tick,
                                       const Raise& raise,
                                       const Expand& expand) {
        auto minimum = static_cast<ReservationDifferenceBound>(tick(to));
        for (std::size_t from = 0; from < count; ++from) {
            expand();
            minimum = std::max(minimum,
                               static_cast<ReservationDifferenceBound>(tick(from))
                                   + bounds.get(from, to));
        }
        if (minimum > maximum)
            return std::nullopt;
        if (minimum <= static_cast<ReservationDifferenceBound>(tick(to)))
            return false;
        const auto requested = static_cast<std::size_t>(minimum);
        if (!raise(to, requested) || tick(to) < requested)
            return std::nullopt;
        return tick(to) > requested;
    }
};
} // namespace rgn::coordination_detail
