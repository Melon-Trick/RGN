#pragma once
#include <rgn/ffi/abi/budget_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/framework/execution/native_api_execution_control.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/motion/control/navigation_reservation_cbs_search.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/native_api.h>

#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <utility>

namespace rgn::ffi_detail {
inline constexpr auto cbsSearchFamilySize =
    offsetof(RgnReservationCbsSettings, maximum_objective_factor)
    + sizeof(RgnReservationCbsSettings::maximum_objective_factor);
inline constexpr auto cbsBudgetFamilySize = offsetof(RgnReservationCbsSettings, maximum_seconds)
                                            + sizeof(RgnReservationCbsSettings::maximum_seconds);
inline bool readCbsBudgetFamily(const RgnReservationCbsSettings& source,
                                NavigationReservationCbsSettings& result) {
    if (source.struct_size == cbsSearchFamilySize || source.struct_size < cbsSearchFamilySize) {
        result.budget(NavigationReservationCbsBudgetMode::fixed);
        return true;
    }
    if (source.struct_size < cbsBudgetFamilySize || source.reserved_budget)
        return false;
    result.budget(static_cast<NavigationReservationCbsBudgetMode>(source.budget_mode))
        .seconds(source.maximum_seconds);
    return true;
}
// Read only after the common transport has admitted a complete 40/48/current
// prefix. Historical prefixes retain their original exact/factor-one policy,
// even if the current product defaults later select another search family.
inline bool readCbsSearchFamily(const RgnReservationCbsSettings& source,
                                NavigationReservationCbsSettings& result) {
    if (source.struct_size < cbsSearchFamilySize) {
        result.search(NavigationReservationCbsSearchAlgorithm::exact).factor(1.);
        return true;
    }
    if (source.reserved)
        return false;
    result.search(static_cast<NavigationReservationCbsSearchAlgorithm>(source.search_algorithm))
        .factor(source.maximum_objective_factor);
    return true;
}
inline std::optional<NavigationReservationCbsSettings>
cbsSettings(const RgnReservationCbsSettings* settings) {
    NavigationReservationCbsSettings result;
    if (!settings)
        return result;
    if (!validStructure(settings, offsetof(RgnReservationCbsSettings, execution))
        || settings->maximum_nodes > std::numeric_limits<std::size_t>::max()
        || settings->maximum_expansions > std::numeric_limits<std::size_t>::max()
        || settings->maximum_bytes > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    result.nodes(static_cast<std::size_t>(settings->maximum_nodes))
        .expansions(static_cast<std::size_t>(settings->maximum_expansions))
        .bytes(static_cast<std::size_t>(settings->maximum_bytes));
    if (settings->memory_budget)
        result.memory(settings->memory_budget->value);
    constexpr auto legacySize = offsetof(RgnReservationCbsSettings, execution);
    constexpr auto controlledSize = offsetof(RgnReservationCbsSettings, search_algorithm);
    if (settings->struct_size != legacySize && settings->struct_size != controlledSize
        && settings->struct_size < cbsSearchFamilySize)
        return std::nullopt;
    if (settings->struct_size >= controlledSize) {
        const auto control = executionControl(settings->execution);
        if (!control)
            return std::nullopt;
        result.control(*control);
    }
    if (!readCbsSearchFamily(*settings, result) || !readCbsBudgetFamily(*settings, result))
        return std::nullopt;
    return result.valid() ? std::optional{std::move(result)} : std::nullopt;
}
} // namespace rgn::ffi_detail
