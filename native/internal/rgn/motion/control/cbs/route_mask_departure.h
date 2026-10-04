#pragma once
#include <rgn/motion/control/reservation_cbs_search.h>

#include <bit>
namespace rgn::coordination_detail {
// Shared unary minimum over a nonempty route mask, using the existing routed
// oracle, objective, canonical ties and per-route work admission. Borrowed
// only.
template <class Context>
std::optional<CbsOption>
cbsRouteMaskDeparture(Context& context, std::size_t agent, std::uint64_t mask) {
    static_assert(CbsRoutedDepartureOracle<decltype(context.earliest)>);
    static_assert(CbsArrivalObjective<decltype(context.cost)>);
    static_assert(CbsWorkAdmission<decltype(context.expand)>);
    std::optional<CbsOption> best;
    double bestCost{};
    for (auto remaining = mask; remaining; remaining &= remaining - 1) {
        context.expand();
        auto route = static_cast<std::size_t>(std::countr_zero(remaining));
        auto option = context.earliest(
            agent, std::nullopt, std::span<const CbsFixedOccupancy>{}, std::nullopt, route);
        if (!option)
            continue;
        double cost = context.cost(agent, *option);
        if (!best || cost < bestCost || (cost == bestCost && *option < *best)) {
            best = option;
            bestCost = cost;
        }
    }
    return best;
}
} // namespace rgn::coordination_detail
