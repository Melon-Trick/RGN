#pragma once
#include <rgn/planning/coordination/navigation_reservations.h>

#include <optional>

namespace rgn_editor {
struct Document;
/// Pure configuration adapter shared by the runner, codec, report and controls.
/// Returns no value for invalid limits or a nonfinite maximum waiting duration.
/// Does not quantize, change defaults or expand the user's departure window.
[[nodiscard]] std::optional<rgn::NavigationReservationSettings>
reservationSettings(const Document& document) noexcept;
} // namespace rgn_editor
