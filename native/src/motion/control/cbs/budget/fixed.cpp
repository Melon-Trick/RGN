#include <rgn/motion/control/cbs/budget/contract.h>
namespace rgn::coordination_detail {
CbsBudgetPlan CbsFixedBudget::prepare(const NavigationReservationCbsSettings& settings) {
    return {settings.maximumNodes,
            settings.maximumExpansions,
            std::chrono::steady_clock::time_point::max()};
}
std::size_t CbsFixedBudget::cacheCapacity(const NavigationReservationCbsSettings& settings,
                                          CbsCacheDomainExtent) {
    return settings.maximumNodes;
}
} // namespace rgn::coordination_detail
