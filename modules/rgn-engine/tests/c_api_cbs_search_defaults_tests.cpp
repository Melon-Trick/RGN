#include <rgn/ffi/coordination/native_api_cbs_shared.h>
#include <rgn/motion/control/navigation_reservation_cbs_budget.h>
#include <rgn/motion/control/navigation_reservation_cbs_search.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/native_api.h>

#include <cstdint>
#include <initializer_list>
#include <iostream>

using namespace rgn;
int main() {
    RgnReservationCbsSettings source = RGN_RESERVATION_CBS_SETTINGS_INIT;
    source.search_algorithm = UINT32_MAX;
    source.maximum_objective_factor = 0;
    source.reserved = 1;
    for (std::uint32_t size : {40U, 48U}) {
        source.struct_size = size;
        auto evolvedDefaults = NavigationReservationCbsSettings{}
                                   .search(NavigationReservationCbsSearchAlgorithm::boundedArrival)
                                   .factor(1.25);
        if (!ffi_detail::readCbsSearchFamily(source, evolvedDefaults) || !evolvedDefaults.valid()
            || evolvedDefaults.searchAlgorithm != NavigationReservationCbsSearchAlgorithm::exact
            || evolvedDefaults.maximumObjectiveFactor != 1.)
            return 1;
    }
    source.struct_size = 64; // Published ABI 1.122 tail stays readable after future appends.
    NavigationReservationCbsSettings destination;
    if (ffi_detail::readCbsSearchFamily(source, destination))
        return 1;
    source.reserved = 0;
    source.search_algorithm = RGN_RESERVATION_CBS_SEARCH_BOUNDED_ARRIVAL;
    source.maximum_objective_factor = 1.25;
    if (!ffi_detail::readCbsSearchFamily(source, destination) || !destination.valid()
        || destination.searchAlgorithm != NavigationReservationCbsSearchAlgorithm::boundedArrival
        || destination.maximumObjectiveFactor != 1.25)
        return 1;
    for (std::uint32_t retired : {2U, UINT32_MAX}) {
        source.search_algorithm = retired;
        if (!ffi_detail::readCbsSearchFamily(source, destination) || destination.valid()
            || NavigationReservationCbsSettings{}
                   .search(static_cast<NavigationReservationCbsSearchAlgorithm>(retired))
                   .factor(1.25)
                   .valid())
            return 1;
    }
    std::cout << "legacy prefixes preserve exact policy independently of product defaults\n";
    source = RGN_RESERVATION_CBS_SETTINGS_INIT;
    source.budget_mode = RGN_RESERVATION_CBS_BUDGET_TIME_AND_MEMORY;
    source.maximum_seconds = 2;
    source.maximum_nodes = source.maximum_expansions = 0;
    NavigationReservationCbsSettings automatic;
    automatic.nodes(0).expansions(0);
    if (!ffi_detail::readCbsBudgetFamily(source, automatic)
        || automatic.budgetMode != NavigationReservationCbsBudgetMode::timeAndMemory
        || automatic.maximumSeconds != 2 || !automatic.valid())
        return 1;
    for (std::uint32_t size = 65; size < 80; ++size) {
        source.struct_size = size;
        if (ffi_detail::readCbsBudgetFamily(source, automatic))
            return 1;
    }
    source.struct_size = 64;
    source.maximum_nodes = source.maximum_expansions = 1;
    NavigationReservationCbsSettings legacy;
    if (!ffi_detail::readCbsBudgetFamily(source, legacy)
        || legacy.budgetMode != NavigationReservationCbsBudgetMode::fixed)
        return 1;
    source.struct_size = sizeof(source);
    source.budget_mode = 99;
    if (ffi_detail::readCbsBudgetFamily(source, automatic) && automatic.valid())
        return 1;
    source.budget_mode = RGN_RESERVATION_CBS_BUDGET_TIME_AND_MEMORY;
    source.maximum_seconds = 0;
    if (ffi_detail::readCbsBudgetFamily(source, automatic) && automatic.valid())
        return 1;
    source.maximum_seconds = 2;
    source.reserved_budget = 1;
    if (ffi_detail::readCbsBudgetFamily(source, automatic))
        return 1;
    return 0;
}
