#pragma once
#include <rgn/motion/control/cbs/difference_bounds/bounds_contract.h>
#include <rgn/motion/control/cbs/difference_bounds/constraint_contract.h>
#include <rgn/motion/control/cbs/difference_bounds/dense_edge_closure.h>
#include <rgn/motion/control/cbs/difference_bounds/edge_closure_contract.h>

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <optional>
namespace rgn::coordination_detail {
// First relax column `to` and row `from`, recording their strict improvements.
// If i is not selected, old D[i,to] >= D[i,from]+gap; closedness bounds every
// remaining candidate by old D[i,j]. The dual row argument excludes columns.
// Incoming column `from` and outgoing row `to` are unchanged by an admitted
// nonpositive cycle, so priming does not change the subsequent candidates.
// Both primes are paid real relaxations, not an additional uncharged survey.
struct ReservationAffectedEdgeClosure {
    template <ReservationDifferenceBoundsView View, class Expand>
    bool operator()(View bounds,
                    std::size_t count,
                    ReservationDifferenceBound maximum,
                    ReservationPreparedDifferenceConstraint prepared,
                    const Expand& expand) const {
        using Status = ReservationDifferenceConstraintStatus;
        if (prepared.status == Status::redundant)
            return true;
        if (prepared.status == Status::contradiction)
            return false;
        if (count > 64)
            return ReservationDenseEdgeClosure{}(bounds, count, maximum, prepared, expand);
        std::uint64_t sources{}, destinations = std::uint64_t{1} << prepared.edge.to;
        for (std::size_t first = 0; first < count; ++first) {
            const auto changed =
                relax(bounds, first, prepared.edge.to, maximum, prepared.edge, expand);
            if (!changed)
                return false;
            if (*changed)
                sources |= std::uint64_t{1} << first;
        }
        for (std::size_t last = 0; last < count; ++last) {
            if (last == prepared.edge.to)
                continue;
            const auto changed =
                relax(bounds, prepared.edge.from, last, maximum, prepared.edge, expand);
            if (!changed)
                return false;
            if (*changed)
                destinations |= std::uint64_t{1} << last;
        }
        sources &= ~(std::uint64_t{1} << prepared.edge.from);
        destinations &= ~(std::uint64_t{1} << prepared.edge.to);
        return complete(bounds, sources, destinations, maximum, prepared.edge, expand);
    }

private:
    template <class View, class Expand>
    static std::optional<bool> relax(View bounds,
                                     std::size_t first,
                                     std::size_t last,
                                     ReservationDifferenceBound maximum,
                                     ReservationDifferenceEdge edge,
                                     const Expand& expand) {
        expand();
        const auto value = bounds.get(first, edge.from) + edge.gap + bounds.get(edge.to, last);
        if (value > maximum)
            return std::nullopt;
        const auto original = bounds.get(first, last);
        bounds.set(first, last, std::max(original, value));
        return value > original;
    }
    template <class View, class Expand>
    static bool complete(View bounds,
                         std::uint64_t sources,
                         std::uint64_t destinations,
                         ReservationDifferenceBound maximum,
                         ReservationDifferenceEdge edge,
                         const Expand& expand) {
        while (sources) {
            const auto first = static_cast<std::size_t>(std::countr_zero(sources));
            sources &= sources - 1;
            auto remaining = destinations;
            while (remaining) {
                const auto last = static_cast<std::size_t>(std::countr_zero(remaining));
                remaining &= remaining - 1;
                if (!relax(bounds, first, last, maximum, edge, expand))
                    return false;
            }
        }
        return true;
    }
};
} // namespace rgn::coordination_detail
