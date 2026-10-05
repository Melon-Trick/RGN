#pragma once
#include <rgn/motion/control/cbs/route_mask_departure.h>
#include <rgn/motion/control/reservation_cbs_route_support_contract.h>
#include <rgn/motion/control/reservation_route_mask_storage_contract.h>

#include <array>
#include <utility>
namespace rgn::coordination_detail {
struct CbsRouteSupportNormalization {
    template <class Context, class Node>
    CbsRouteNormalizationStatus operator()(Context& context,
                                           Node& node,
                                           std::size_t a,
                                           std::size_t b,
                                           CbsSupportedRouteMasks reduced) const {
        if (!reduced.first || !reduced.second)
            return CbsRouteNormalizationStatus::infeasible;
        bool changed = false;
        for (const auto& [agent, mask] :
             std::array{std::pair{a, reduced.first}, std::pair{b, reduced.second}}) {
            if (mask == node.constraints.routes[agent])
                continue;
            assignReservationRouteMask(node.constraints.routes[agent], mask);
            changed = true;
            if (!(mask & (std::uint64_t{1} << node.options[agent].route))) {
                const auto option = cbsRouteMaskDeparture(context, agent, mask);
                if (!option)
                    return CbsRouteNormalizationStatus::infeasible;
                node.options[agent] = *option;
            }
        }
        if (changed)
            context.assignCost(node);
        return changed ? CbsRouteNormalizationStatus::changed
                       : CbsRouteNormalizationStatus::unchanged;
    }
};
} // namespace rgn::coordination_detail
