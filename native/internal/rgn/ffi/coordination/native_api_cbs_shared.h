#pragma once
#include <rgn/ffi/abi/budget_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/framework/execution/native_api_execution_control.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/native_api.h>

#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <utility>

namespace rgn::ffi_detail {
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
    if (settings->struct_size != legacySize && settings->struct_size < sizeof(*settings))
        return std::nullopt;
    if (settings->struct_size >= sizeof(*settings)) {
        const auto control = executionControl(settings->execution);
        if (!control)
            return std::nullopt;
        result.control(*control);
    }
    return result.valid() ? std::optional{std::move(result)} : std::nullopt;
}
} // namespace rgn::ffi_detail
