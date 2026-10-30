#include <rgn/framework/execution/relative_deadline.h>
#include <rgn/motion/control/cbs/budget/contract.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_failure.h>

#include <chrono>
#include <cstddef>
#include <initializer_list>

namespace rgn::coordination_detail {
CbsBudgetPlan CbsTimeMemoryBudget::prepare(const NavigationReservationCbsSettings& settings) {
    const auto deadline = execution_detail::relativeDeadline(settings.maximumSeconds,
                                                             std::chrono::steady_clock::now());
    if (!deadline)
        throw query_detail::QueryFailure(PathStatus::invalidRequest);
    return {CbsBudgetPlan::unlimitedCount, CbsBudgetPlan::unlimitedCount, *deadline};
}
std::size_t CbsTimeMemoryBudget::cacheCapacity(const NavigationReservationCbsSettings&,
                                               CbsCacheDomainExtent domain) {
    const auto maximum = CbsBudgetPlan::unlimitedCount;
    if (!domain.agents || !domain.maximumRoutes)
        return 0;
    // Saturation protects representability only; allocation is separately bounded.
    if (domain.delaySteps == maximum)
        return maximum;
    auto extent = domain.delaySteps + 1;
    for (const auto dimension : {domain.agents, domain.maximumRoutes}) {
        if (extent > maximum / dimension)
            return maximum;
        extent *= dimension;
    }
    return extent;
}
} // namespace rgn::coordination_detail
