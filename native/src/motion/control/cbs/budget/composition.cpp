#include <rgn/framework/dispatch/static_algorithm_table.h>
#include <rgn/motion/control/cbs/budget/contract.h>
#include <rgn/planning/core/query_failure.h>

#include <array>
#include <utility>
namespace rgn::coordination_detail {
namespace {
static_assert(CbsBudgetPolicy<CbsFixedBudget> && CbsBudgetPolicy<CbsTimeMemoryBudget>);
struct Operations {
    CbsBudgetPlan (*prepare)(const NavigationReservationCbsSettings&);
    std::size_t (*cacheCapacity)(const NavigationReservationCbsSettings&, CbsCacheDomainExtent);
};
constexpr foundation_detail::StaticAlgorithmTable<NavigationReservationCbsBudgetMode,
                                                  Operations,
                                                  reservationCbsBudgetModes.size()>
    policies(std::array{
        std::pair{NavigationReservationCbsBudgetMode::fixed,
                  Operations{&CbsFixedBudget::prepare, &CbsFixedBudget::cacheCapacity}},
        std::pair{NavigationReservationCbsBudgetMode::timeAndMemory,
                  Operations{&CbsTimeMemoryBudget::prepare, &CbsTimeMemoryBudget::cacheCapacity}}});
const Operations& selected(const NavigationReservationCbsSettings& settings) {
    const auto* operations = policies.find(settings.budgetMode);
    if (!settings.valid() || !operations)
        throw query_detail::QueryFailure(PathStatus::invalidRequest);
    return *operations;
}
} // namespace
CbsBudgetPlan composeCbsBudget(const NavigationReservationCbsSettings& settings) {
    return selected(settings).prepare(settings);
}
std::size_t composeCbsCacheCapacity(const NavigationReservationCbsSettings& settings,
                                    CbsCacheDomainExtent domain) {
    return selected(settings).cacheCapacity(settings, domain);
}
} // namespace rgn::coordination_detail
