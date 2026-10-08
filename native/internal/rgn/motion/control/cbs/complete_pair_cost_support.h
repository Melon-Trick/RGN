#pragma once
#include <rgn/motion/control/cbs/routed_cost_options.h>

#include <algorithm>
#include <bit>
#include <utility>
namespace rgn::coordination_detail {
// Composition selects unary enumeration; the shared join owns exact-cost
// support, preserving all second-side ties. Geometry and resource admission
// remain in the context. This service does not select or strengthen a bound.
template <class Unary = CbsRoutedCostOptions>
struct CbsCompletePairCostSupport {
    [[no_unique_address]] Unary unary{};
    template <CbsPairCostSupportServices Context>
    std::optional<CbsPairCostSupport>
    operator()(Context& context,
               CbsRoutePairQuery query,
               double cost,
               std::optional<framework_detail::ExactDyadicSumCertificate> proof) const {
        static_assert(CbsRoutedCostOptionsStrategy<Unary, Context>);
        context.expand();
        if (!proof || !proof->integerUnits(cost) || !admitted(context.count, query))
            return std::nullopt;
        const auto first =
            unary(context, query.a, query.firstRoutes, query.firstTick, cost, *proof);
        const auto second =
            unary(context, query.b, query.secondRoutes, query.secondTick, cost, *proof);
        if (!first || !second)
            return std::nullopt;
        CbsPairCostSupport result(query, cost, context.memory);
        for (const auto& option : *first)
            append(context, query, option, *second, result);
        return result;
    }

private:
    static bool admitted(std::size_t count, CbsRoutePairQuery query) {
        return query.a < count && query.b < count && query.a != query.b && query.firstRoutes
               && query.secondRoutes && (!query.firstTick || std::has_single_bit(query.firstRoutes))
               && (!query.secondTick || std::has_single_bit(query.secondRoutes));
    }
    template <class Context>
    static void append(Context& context,
                       CbsRoutePairQuery query,
                       CbsCostedDeparture first,
                       std::span<const CbsCostedDeparture> second,
                       CbsPairCostSupport& result) {
        auto next = std::lower_bound(
            second.begin(), second.end(), result.cost, [&](const auto& candidate, double target) {
                context.expand();
                return first.cost + candidate.cost < target;
            });
        for (; next != second.end(); ++next) {
            context.expand();
            if (first.cost + next->cost != result.cost)
                break;
            if (!context.conflict(query.a, first.option, query.b, next->option))
                result.options.push_back({first.option, next->option});
        }
    }
};
} // namespace rgn::coordination_detail
