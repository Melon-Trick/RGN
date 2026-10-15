#include <rgn/planning/coordination/navigation_reservations.h>

#include <cmath>
#include <optional>

#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/reservation_settings.h>

namespace rgn_editor {
std::optional<rgn::NavigationReservationSettings>
reservationSettings(const Document& document) noexcept {
    auto settings = rgn::NavigationReservationSettings{}
                        .agents(document.reservationRecovery.maximumAgents)
                        .points(document.reservationRecovery.maximumPoints)
                        .delayStep(document.reservationDelayStepSeconds)
                        .delaySteps(document.reservationDelaySteps);
    if (!settings.valid()
        || !std::isfinite(static_cast<double>(settings.maximumDelaySteps)
                          * settings.delayStepSeconds))
        return std::nullopt;
    return settings;
}
} // namespace rgn_editor
