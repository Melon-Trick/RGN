#pragma once

#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <cstddef>
#include <functional>
#include <memory_resource>
#include <optional>

namespace beyond_the_stars::motion_detail {
[[nodiscard]] inline PathStatus reservationPathStatus(ReservationStatus status) noexcept {
    switch (status) {
        case ReservationStatus::success:
            return PathStatus::success;
        case ReservationStatus::conflict:
            return PathStatus::noPath;
        case ReservationStatus::stale:
            return PathStatus::staleVolume;
        case ReservationStatus::budgetExceeded:
            return PathStatus::budgetExceeded;
        case ReservationStatus::invalidRequest:
            return PathStatus::invalidRequest;
    }
    return PathStatus::invalidRequest;
}
[[nodiscard]] inline std::optional<NavigationReservationRecovery>
invalidRecoveryGroup(std::size_t count, const NavigationReservationRecoverySettings& settings) {
    if (!settings.valid() || count == 0)
        return NavigationReservationRecovery{};
    if (count > settings.maximumAgents || count > settings.maximumPoints / 2) {
        NavigationReservationRecovery result;
        result.status = PathStatus::budgetExceeded;
        result.conflict.status = ReservationStatus::budgetExceeded;
        return result;
    }
    return std::nullopt;
}
/// Shared physical/ownership contract before either priority or CBS departure search.
[[nodiscard]] std::optional<NavigationReservationRecovery>
invalidPreparedReservations(const NavigationReservations& table,
                            std::span<const NavigationPreparedReservation> agents,
                            const NavigationReservationRecoverySettings& settings,
                            NavigationReservationInfo stamp,
                            std::pmr::memory_resource* memory = std::pmr::get_default_resource());
/// Engine adapter for a complete route; kernel admission stays shared with controller/model
/// forecasts. Empty callback retains the ordinary controller behavior.
struct RecoveryForecast {
    std::function<NavigationMotionSchedule(const NavigationMotionScheduleSettings&)> predict;
    bool canWait{};
};
/// Runs the owner's generation/cancellation check after all preview callbacks, before admission.
/// The owner serializes world publication for the entire operation. The callback must not mutate
/// the table; a refusal preserves its previous contents and every live controller.
/// admissionControl may only inspect cancellation flags/clock; called under the table lock,
/// between priority candidates and before committing. It must not call providers or the table.
[[nodiscard]] NavigationReservationRecovery
recoverMotionReservationsChecked(NavigationReservations& table,
                                 std::span<const NavigationReservationRecoveryAgent> agents,
                                 const NavigationReservationRecoverySettings& settings,
                                 const std::function<PathStatus()>& beforePublication,
                                 const std::function<PathStatus()>& admissionControl,
                                 std::span<const RecoveryForecast> forecasts = {});
[[nodiscard]] NavigationReservationRecovery
publishMotionReservationsChecked(NavigationReservations& table,
                                 std::vector<NavigationPreparedReservation> agents,
                                 const NavigationReservationRecoverySettings& settings,
                                 const std::function<PathStatus()>& beforePublication,
                                 const std::function<PathStatus()>& admissionControl);
[[nodiscard]] NavigationReservationRecovery
publishPriorityMotionReservationsChecked(NavigationReservations& table,
                                         std::vector<NavigationPreparedReservation> agents,
                                         const NavigationReservationRecoverySettings& settings,
                                         const std::function<PathStatus()>& beforePublication,
                                         const std::function<PathStatus()>& admissionControl);
[[nodiscard]] NavigationReservationRecovery
publishCbsMotionReservationsChecked(NavigationReservations& table,
                                    std::span<const NavigationPreparedReservation> agents,
                                    const NavigationReservationRecoverySettings& recovery,
                                    const NavigationReservationCbsSettings& settings,
                                    const QueryControl& control,
                                    const std::function<PathStatus()>& beforePublication,
                                    const std::function<PathStatus()>& admissionControl);
} // namespace beyond_the_stars::motion_detail
