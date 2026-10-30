#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace rgn {
/// Resource policy for a synchronous physical CBS preview. Automatic counts
/// grow with actual search; elapsed time is checked cooperatively and admitted
/// memory is bounded by the existing local/shared ledgers.
/// Neither mode estimates feasibility or changes the selected objective guarantee.
enum class NavigationReservationCbsBudgetMode : std::uint32_t {
    fixed,
    timeAndMemory
};
/// Immutable identities consumed by bindings and editor persistence/controls.
struct NavigationReservationCbsBudgetCapabilities {
    NavigationReservationCbsBudgetMode mode;
    const char* key;
    const char* label;
    bool fixedCounts;
    [[nodiscard]] bool acceptsSeconds(double seconds) const noexcept {
        return std::isfinite(seconds) && (fixedCounts ? seconds >= 0 : seconds > 0);
    }
};
inline constexpr std::array reservationCbsBudgetModes{
    NavigationReservationCbsBudgetCapabilities{
        NavigationReservationCbsBudgetMode::fixed, "fixed", "Quotas fixes", true},
    NavigationReservationCbsBudgetCapabilities{NavigationReservationCbsBudgetMode::timeAndMemory,
                                               "time_and_memory",
                                               "Automatique - temps et memoire",
                                               false}};
[[nodiscard]] inline const NavigationReservationCbsBudgetCapabilities*
reservationCbsBudgetCapabilities(NavigationReservationCbsBudgetMode mode) noexcept {
    const auto index = static_cast<std::size_t>(mode);
    return index < reservationCbsBudgetModes.size() ? &reservationCbsBudgetModes[index] : nullptr;
}
} // namespace rgn
