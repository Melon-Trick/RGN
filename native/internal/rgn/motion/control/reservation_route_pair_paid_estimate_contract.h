#pragma once
#include <rgn/motion/control/reservation_pair_estimate_contract.h>
namespace rgn::coordination_detail {
// Synchronous result of the SAME paid whole-mask/scalar relaxation query.
// exact is explicit producer provenance, never inferred from positivity,
// identities or cost values. A partial mask cutoff is an upper certificate
// on the uncapped minimum, safe only for nonpositive impact at current>=cost.
// Complete absent cost means relaxed noPath. Same immutable query, units,
// ownership and primed-read/work/cancellation protocol as the cost-only port.
// This transports the estimate; it grants no replay credit or physical optimum.
template <class Strategy, class Context, class Storage, class Oracle, class First>
concept CbsRoutePairPaidEstimateStrategy = requires(const Strategy& strategy,
                                                    Context& context,
                                                    const CbsRoutePairQuery& query,
                                                    double current,
                                                    Storage& storage,
                                                    const Oracle& oracle,
                                                    const First& first) {
    {
        strategy.estimate(context, query, current, storage, oracle, first)
    } -> std::same_as<CbsPairEstimate>;
};
} // namespace rgn::coordination_detail
