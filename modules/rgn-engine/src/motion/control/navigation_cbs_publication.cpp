#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/cbs/execution_control.h>
#include <rgn/motion/control/cbs/scheduler.h>
#include <rgn/motion/control/navigation_cbs_reservations.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/control/reservation/candidate_view.h>
#include <rgn/motion/control/reservation/catalog_publication.h>
#include <rgn/motion/control/reservation/recovery_validation.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_failure.h>
#include <rgn/planning/core/query_options.h>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <limits>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>
namespace rgn {
namespace {
using Failure = query_detail::QueryFailure;
ReservationStatus reservationFailure(PathStatus status) {
    if (status == PathStatus::budgetExceeded)
        return ReservationStatus::budgetExceeded;
    if (status == PathStatus::staleVolume)
        return ReservationStatus::stale;
    if (status == PathStatus::noPath)
        return ReservationStatus::conflict;
    return ReservationStatus::invalidRequest;
}
} // namespace
namespace {
NavigationReservationRecovery previewChecked(const NavigationReservations& table,
                                             motion_detail::ReservationCandidateView agents,
                                             std::vector<std::size_t>* selectedRoutes,
                                             NavigationReservationCbsMetrics* metrics,
                                             const NavigationReservationRecoverySettings& recovery,
                                             const NavigationReservationCbsSettings& settings,
                                             const QueryControl& control,
                                             const std::function<PathStatus()>& admissionControl) {
    NavigationReservationRecovery result;
    NavigationReservationCbsMetrics ignored;
    auto& measured = metrics ? *metrics : ignored;
    try {
        result = coordination_detail::ReservationCbsScheduler::preview(
            table, agents, selectedRoutes, measured, recovery, settings, control, admissionControl);
        if (result.status == PathStatus::success)
            return result;
    } catch (const Failure& failure) {
        result.status = failure.status;
    } catch (const std::bad_alloc&) {
        result.status = PathStatus::budgetExceeded;
    } catch (const std::length_error&) {
        result.status = PathStatus::budgetExceeded;
    }
    result.schedules.clear();
    if (selectedRoutes)
        selectedRoutes->clear();
    result.conflict.status = reservationFailure(result.status);
    return result;
}
void publishPreview(NavigationReservations& table,
                    motion_detail::ReservationCandidateView agents,
                    NavigationReservationRecovery& result,
                    std::size_t routeCapacity,
                    NavigationReservationCbsMetrics* metrics,
                    const NavigationReservationRecoverySettings& recovery,
                    const NavigationReservationCbsSettings& settings,
                    const QueryControl& control,
                    const std::function<PathStatus()>& beforePublication,
                    const std::function<PathStatus()>& admissionControl) {
    if (result.status != PathStatus::success)
        return;
    try {
        // Preview's returned payload becomes caller-owned. During publication admit it again
        // together with request storage; table transaction payload retains its own point quota.
        std::size_t bytes{};
        const auto account = [&](std::size_t count, std::size_t size) {
            if (count > (std::numeric_limits<std::size_t>::max() - bytes) / size)
                throw Failure(PathStatus::budgetExceeded);
            bytes += count * size;
        };
        account(routeCapacity, sizeof(std::size_t));
        account(result.schedules.capacity(), sizeof(NavigationMotionSchedule));
        for (const auto& schedule : result.schedules)
            account(schedule.points.capacity(), sizeof(NavigationTimedPoint));
        account(agents.size(), sizeof(NavigationReservationRequest));
        if (bytes > settings.maximumBytes)
            throw Failure(PathStatus::budgetExceeded);
        const auto sharedBudget =
            control.memoryBudget ? control.memoryBudget : settings.sharedMemory();
        auto publicationCharge = sharedBudget ? sharedBudget->tryReserve(bytes)
                                              : std::optional<RetainedMemoryBudget::Reservation>{};
        if (sharedBudget && !publicationCharge)
            throw Failure(PathStatus::budgetExceeded);
        if (metrics)
            metrics->peakAdmittedBytes = std::max(metrics->peakAdmittedBytes, bytes);
        std::vector<NavigationReservationRequest> requests;
        requests.reserve(agents.size());
        for (std::size_t a = 0; a < agents.size(); ++a)
            requests.push_back({agents.routes(a).front().execution.identity,
                                agents.routes(a).front().execution.radius + recovery.trackingMargin,
                                result.schedules[a].points});
        motion_detail::checkCbsExecution(control, settings);
        for (const auto* callback : {&beforePublication, &admissionControl}) {
            if (*callback) {
                const auto status = (*callback)();
                if (status != PathStatus::success)
                    throw Failure(status);
            }
        }
        motion_detail::checkCbsExecution(control, settings);
        result.conflict = table.reserveAll(agents.routes(0).front().execution.revision, requests);
        result.status = motion_detail::reservationPathStatus(result.conflict.status);
    } catch (const Failure& failure) {
        result.status = failure.status;
    } catch (const std::bad_alloc&) {
        result.status = PathStatus::budgetExceeded;
    } catch (const std::length_error&) {
        result.status = PathStatus::budgetExceeded;
    }
    if (result.status != PathStatus::success) {
        result.conflict.status = reservationFailure(result.status);
        result.schedules.clear();
        if (metrics)
            metrics->totalArrivalSeconds = 0;
    }
}

} // namespace
NavigationReservationRecovery
previewCbsMotionReservations(const NavigationReservations& table,
                             std::span<const NavigationPreparedReservation> agents,
                             const NavigationReservationRecoverySettings& recovery,
                             const NavigationReservationCbsSettings& settings,
                             const QueryControl& control) {
    return previewChecked(table,
                          motion_detail::ReservationCandidateView(agents),
                          nullptr,
                          nullptr,
                          recovery,
                          settings,
                          control,
                          {});
}
NavigationReservationRecovery motion_detail::publishCbsMotionReservationsChecked(
    NavigationReservations& table,
    std::span<const NavigationPreparedReservation> agents,
    const NavigationReservationRecoverySettings& recovery,
    const NavigationReservationCbsSettings& settings,
    const QueryControl& control,
    const std::function<PathStatus()>& beforePublication,
    const std::function<PathStatus()>& admissionControl) {
    const motion_detail::ReservationCandidateView view(agents);
    auto result = previewChecked(
        table, view, nullptr, nullptr, recovery, settings, control, admissionControl);
    publishPreview(table,
                   view,
                   result,
                   0,
                   nullptr,
                   recovery,
                   settings,
                   control,
                   beforePublication,
                   admissionControl);
    return result;
}
NavigationReservationRecovery
publishCbsMotionReservations(NavigationReservations& table,
                             std::span<const NavigationPreparedReservation> agents,
                             const NavigationReservationRecoverySettings& recovery,
                             const NavigationReservationCbsSettings& settings,
                             const QueryControl& control) {
    return motion_detail::publishCbsMotionReservationsChecked(
        table, agents, recovery, settings, control, {}, {});
}
NavigationReservationCatalogRecovery
previewCbsReservationCatalog(const NavigationReservations& table,
                             std::span<const NavigationPreparedReservationCatalog> agents,
                             const NavigationReservationRecoverySettings& recovery,
                             const NavigationReservationCbsSettings& settings,
                             const QueryControl& control) {
    NavigationReservationCatalogRecovery result;
    result.recovery = previewChecked(table,
                                     motion_detail::ReservationCandidateView(agents),
                                     &result.selectedRoutes,
                                     &result.metrics,
                                     recovery,
                                     settings,
                                     control,
                                     {});
    return result;
}
NavigationReservationCatalogRecovery
motion_detail::publishCbsCatalogChecked(NavigationReservations& table,
                                        ReservationCandidateView agents,
                                        const NavigationReservationRecoverySettings& recovery,
                                        const NavigationReservationCbsSettings& settings,
                                        const QueryControl& control,
                                        const std::function<PathStatus()>& beforePublication,
                                        const std::function<PathStatus()>& admissionControl) {
    NavigationReservationCatalogRecovery result;
    const motion_detail::ReservationCandidateView view(agents);
    result.recovery = previewChecked(table,
                                     view,
                                     &result.selectedRoutes,
                                     &result.metrics,
                                     recovery,
                                     settings,
                                     control,
                                     admissionControl);
    publishPreview(table,
                   view,
                   result.recovery,
                   result.selectedRoutes.capacity(),
                   &result.metrics,
                   recovery,
                   settings,
                   control,
                   beforePublication,
                   admissionControl);
    if (result.recovery.status != PathStatus::success)
        result.selectedRoutes.clear();
    return result;
}
NavigationReservationCatalogRecovery
publishCbsReservationCatalog(NavigationReservations& table,
                             std::span<const NavigationPreparedReservationCatalog> agents,
                             const NavigationReservationRecoverySettings& recovery,
                             const NavigationReservationCbsSettings& settings,
                             const QueryControl& control) {
    return motion_detail::publishCbsCatalogChecked(table,
                                                   motion_detail::ReservationCandidateView(agents),
                                                   recovery,
                                                   settings,
                                                   control,
                                                   {},
                                                   {});
}
} // namespace rgn
