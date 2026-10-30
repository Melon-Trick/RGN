#pragma once
#include <rgn/motion/control/cbs/difference_bounds/bounds_contract.h>
#include <rgn/motion/control/cbs/difference_bounds/closed_departure_propagation.h>
#include <rgn/motion/control/cbs/difference_bounds/constraint_contract.h>
#include <rgn/motion/control/cbs/difference_bounds/seeded_contract.h>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <optional>
namespace rgn::coordination_detail {
// A single inserted edge induces t[from]+gap at `to`. Closedness then makes
// one row sufficient for every exact raise: D[s,j]+D[j,k] <= D[s,k]. Only a
// unary jump beyond its request produces a new seed. The fixed local work-list
// uses no allocator; unsupported widths use the existing complete propagation.
struct ReservationSeededClosedPropagation {
    template <ReservationDifferenceBoundsReadView View, class Tick, class Raise, class Expand>
    bool operator()(View bounds,
                    std::size_t count,
                    ReservationDifferenceBound maximum,
                    ReservationPreparedDifferenceConstraint prepared,
                    const Tick& tick,
                    const Raise& raise,
                    const Expand& expand) const {
        using Status = ReservationDifferenceConstraintStatus;
        if (prepared.status == Status::contradiction)
            return false;
        if (prepared.status == Status::redundant)
            return true;
        if (count > 64)
            return ReservationClosedDeparturePropagation{}(
                bounds, count, maximum, tick, raise, expand);
        expand();
        const auto request =
            static_cast<ReservationDifferenceBound>(tick(prepared.edge.from)) + prepared.edge.gap;
        const auto initial = enforce(prepared.edge.to, request, maximum, tick, raise);
        if (!initial)
            return false;
        if (!*initial)
            return true;
        std::uint64_t pending = std::uint64_t{1} << prepared.edge.to;
        while (pending) {
            expand();
            const auto seed = static_cast<std::size_t>(std::countr_zero(pending));
            pending &= pending - 1;
            if (!spread(bounds, count, maximum, seed, pending, tick, raise, expand))
                return false;
        }
        return true;
    }

private:
    // Result says whether a raise changed this departure. This initial seed
    // must propagate even when the unary oracle reaches the request exactly.
    template <class Tick, class Raise>
    static std::optional<bool> enforce(std::size_t actor,
                                       ReservationDifferenceBound request,
                                       ReservationDifferenceBound maximum,
                                       const Tick& tick,
                                       const Raise& raise) {
        if (request > maximum)
            return std::nullopt;
        if (request <= static_cast<ReservationDifferenceBound>(tick(actor)))
            return false;
        const auto minimum = static_cast<std::size_t>(request);
        if (!raise(actor, minimum) || tick(actor) < minimum)
            return std::nullopt;
        return true;
    }
    template <class View, class Tick, class Raise, class Expand>
    static bool spread(View bounds,
                       std::size_t count,
                       ReservationDifferenceBound maximum,
                       std::size_t seed,
                       std::uint64_t& pending,
                       const Tick& tick,
                       const Raise& raise,
                       const Expand& expand) {
        const auto departure = static_cast<ReservationDifferenceBound>(tick(seed));
        for (std::size_t actor = 0; actor < count; ++actor) {
            expand();
            const auto request = departure + bounds.get(seed, actor);
            const auto changed = enforce(actor, request, maximum, tick, raise);
            if (!changed)
                return false;
            if (*changed && static_cast<ReservationDifferenceBound>(tick(actor)) > request)
                pending |= std::uint64_t{1} << actor;
        }
        return true;
    }
};
} // namespace rgn::coordination_detail
