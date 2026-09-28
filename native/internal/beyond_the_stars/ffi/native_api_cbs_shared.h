#pragma once

#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/motion/control/navigation_reservation_cbs_settings.h>

#include <limits>
#include <optional>

namespace beyond_the_stars::ffi_detail {
inline std::optional<NavigationReservationCbsSettings>
cbsSettings(const BtsReservationCbsSettings* settings) {
    NavigationReservationCbsSettings result;
    if (!settings)
        return result;
    if (!validStructure(settings, sizeof(*settings))
        || settings->maximum_nodes > std::numeric_limits<std::size_t>::max()
        || settings->maximum_expansions > std::numeric_limits<std::size_t>::max()
        || settings->maximum_bytes > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    result.nodes(static_cast<std::size_t>(settings->maximum_nodes))
        .expansions(static_cast<std::size_t>(settings->maximum_expansions))
        .bytes(static_cast<std::size_t>(settings->maximum_bytes));
    if (settings->memory_budget)
        result.memory(settings->memory_budget->value);
    return result.valid() ? std::optional{std::move(result)} : std::nullopt;
}
} // namespace beyond_the_stars::ffi_detail
