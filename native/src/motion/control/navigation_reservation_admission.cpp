#include <beyond_the_stars/motion/control/navigation_reservation_cbs_settings.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/motion/control/reservation_recovery_validation.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <array>
#include <functional>
#include <utility>
#include <vector>

namespace beyond_the_stars::motion_detail {
namespace {
NavigationReservationRecovery cbs(NavigationReservations& table,
                                  std::vector<NavigationPreparedReservation> agents,
                                  const NavigationReservationRecoverySettings& settings,
                                  const std::function<PathStatus()>& beforePublication,
                                  const std::function<PathStatus()>& admissionControl) {
    return publishCbsMotionReservationsChecked(
        table, agents, settings, settings.cbsSettings, {}, beforePublication, admissionControl);
}
constexpr std::array strategies{
    std::pair{NavigationReservationAlgorithm::priority, &publishPriorityMotionReservationsChecked},
    std::pair{NavigationReservationAlgorithm::cbs, &cbs}};
static_assert(strategies[0].first != strategies[1].first);
} // namespace
NavigationReservationRecovery
publishMotionReservationsChecked(NavigationReservations& table,
                                 std::vector<NavigationPreparedReservation> agents,
                                 const NavigationReservationRecoverySettings& settings,
                                 const std::function<PathStatus()>& beforePublication,
                                 const std::function<PathStatus()>& admissionControl) {
    if (!settings.valid())
        return {};
    const auto selected = std::ranges::find_if(
        strategies, [&](const auto& item) { return item.first == settings.algorithm; });
    if (selected == strategies.end())
        return {};
    return selected->second(
        table, std::move(agents), settings, beforePublication, admissionControl);
}
} // namespace beyond_the_stars::motion_detail
