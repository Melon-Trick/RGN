#include <beyond_the_stars/engine/session/navigation_service_state.h>
#include <beyond_the_stars/engine/session/service_planning.h>
#include <beyond_the_stars/motion/control/reservation_recovery_validation.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <span>
#include <utility>
#include <vector>

#include "beyond_the_stars/engine/session/navigation_service.h"
#include "beyond_the_stars/motion/control/navigation_reservation_recovery.h"
#include "beyond_the_stars/motion/control/navigation_reserved_traffic.h"
#include "beyond_the_stars/motion/control/navigation_traffic_arbitration.h"
#include "beyond_the_stars/motion/control/traffic_forecast.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/navigation_query_policy.h"
#include "beyond_the_stars/planning/core/query_options.h"

namespace beyond_the_stars::engine_detail {
NavigationReservedTrafficResult ServicePlanning::reconsiderReservations(
    NavigationService& service,
    NavigationReservations& table,
    std::span<const ReservationReplan> requests,
    const NavigationTrafficSettings& settings,
    const NavigationReservationRecoverySettings& recovery,
    const std::shared_ptr<const NavigationQueryPolicy>& traffic) {
    NavigationReservedTrafficResult result;
    result.traffic.decision = NavigationTrafficDecision::failed;
    result.traffic.status = PathStatus::invalidRequest;
    if (!traffic || !settings.valid() || !recovery.valid() || recovery.braking
        || settings.forecastTimeStep != recovery.timeStep)
        return result;
    QueryControl control;
    for (const auto& request : requests) {
        const auto* agent = service.implementation_
                                ? service.implementation_->resolve(request.observation.agent)
                                : nullptr;
        if (agent && agent->controller.isBraking()) {
            result.traffic.decision = NavigationTrafficDecision::unsupported;
            return result;
        }
        const auto& execution = request.settings.pathfinding.execution;
        control.deadline = std::min(control.deadline, execution.deadline);
        control.addRuntimeCancellationFlag(execution.cancellationFlag);
        for (const auto& flag : execution.runtimeCancellationFlags)
            control.addRuntimeCancellationFlag(flag);
    }
    bool compared{};
    auto admitted = replanReservations(
        service,
        table,
        requests,
        recovery,
        {},
        [&](const auto& current,
            const auto& candidate,
            const auto& validate,
            const auto& interrupt,
            const auto& currentForecasts,
            const auto& candidateForecasts) {
            std::vector<NavigationReservedTrafficAgent> group;
            group.reserve(candidate.size());
            for (std::size_t i = 0; i < candidate.size(); ++i)
                group.push_back({current[i].controller,
                                 candidate[i].controller,
                                 candidate[i].execution,
                                 candidate[i].observed,
                                 candidate[i].dynamics});
            result = motion_detail::compareReservedTrafficChecked(table,
                                                                  group,
                                                                  *traffic,
                                                                  settings,
                                                                  recovery,
                                                                  control,
                                                                  currentForecasts,
                                                                  candidateForecasts);
            compared = true;
            ReservationAdmission admission{std::move(result.candidate), false};
            if (result.traffic.decision != NavigationTrafficDecision::replaced)
                return admission;
            // Stage every output before publication. Provider/policy callbacks run outside
            // reservation locks; the final admission rechecks every third-party reservation.
            std::vector<NavigationReservationRequest> replacements;
            replacements.reserve(candidate.size());
            for (std::size_t i = 0; i < candidate.size(); ++i)
                replacements.push_back({candidate[i].execution.identity,
                                        candidate[i].execution.radius + recovery.trackingMargin,
                                        admission.recovery.schedules[i].points});
            result.traffic.status = validate();
            if (result.traffic.status == PathStatus::success)
                result.traffic.status = interrupt();
            if (result.traffic.status != PathStatus::success) {
                result.traffic.decision = NavigationTrafficDecision::failed;
                admission.recovery.status = result.traffic.status;
                return admission;
            }
            admission.recovery.conflict =
                table.reserveAll(candidate.front().execution.revision, replacements);
            admission.recovery.status =
                motion_detail::reservationPathStatus(admission.recovery.conflict.status);
            result.traffic.status = admission.recovery.status;
            admission.accepted = result.traffic.status == PathStatus::success;
            if (!admission.accepted)
                result.traffic.decision = NavigationTrafficDecision::failed;
            return admission;
        });
    if (!compared)
        result.traffic.status = admitted.status;
    result.candidate = std::move(admitted);
    return result;
}
} // namespace beyond_the_stars::engine_detail
