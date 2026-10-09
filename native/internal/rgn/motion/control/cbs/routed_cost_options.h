#pragma once
#include <rgn/motion/control/cbs/pairs/pair_cost_support_contract.h>

#include <algorithm>
#include <bit>
#include <cstdint>
#include <span>
namespace rgn::coordination_detail {
struct CbsCostedDeparture {
    motion_detail::ReservationDepartureOption option;
    double cost;
};
template <class Strategy, class Context>
concept CbsRoutedCostOptionsStrategy =
    CbsPairCostSupportServices<Context>
    && requires(const Strategy& strategy,
                Context& context,
                framework_detail::ExactDyadicSumCertificate proof) {
           {
               strategy(context, std::size_t{}, std::uint64_t{}, std::size_t{}, double{}, proof)
           } -> std::same_as<std::optional<std::pmr::vector<CbsCostedDeparture>>>;
       };
// Enumerate the actual routed unary oracle, retaining every equal-cost option
// including clock plateaus and holes. Its finite canonical arrival order is
// the monotonicity contract; no linear-clock or uniform tick-cap inference.
struct CbsRoutedCostOptions {
    template <CbsPairCostSupportServices Context>
    std::optional<std::pmr::vector<CbsCostedDeparture>>
    operator()(Context& context,
               std::size_t actor,
               std::uint64_t mask,
               std::size_t minimum,
               double ceiling,
               framework_detail::ExactDyadicSumCertificate proof) const {
        std::pmr::vector<CbsCostedDeparture> result(context.memory);
        for (auto remaining = mask; remaining; remaining &= remaining - 1) {
            const auto route = static_cast<std::size_t>(std::countr_zero(remaining));
            if (!append(context, actor, {route, minimum}, ceiling, proof, result))
                return std::nullopt;
        }
        std::sort(result.begin(), result.end(), [&](const auto& a, const auto& b) {
            context.expand();
            return a.cost != b.cost ? a.cost < b.cost : a.option < b.option;
        });
        return result;
    }

private:
    template <class Context>
    static bool append(Context& context,
                       std::size_t actor,
                       motion_detail::ReservationDepartureOption minimum,
                       double ceiling,
                       framework_detail::ExactDyadicSumCertificate proof,
                       std::pmr::vector<CbsCostedDeparture>& result) {
        std::optional<motion_detail::ReservationDepartureOption> after;
        while (true) {
            context.expand();
            const auto option = context.earliest(
                actor, after, std::span<const CbsFixedOccupancy>{}, minimum, minimum.route);
            if (!option)
                return true;
            const double cost = context.cost(actor, *option);
            if (!proof.integerUnits(cost))
                return false;
            if (cost > ceiling)
                return true;
            result.push_back({*option, cost});
            after = option;
        }
    }
};
} // namespace rgn::coordination_detail
