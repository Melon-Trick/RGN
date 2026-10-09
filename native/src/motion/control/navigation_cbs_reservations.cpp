#include <rgn/motion/control/cbs/arrival_objective.h>
#include <rgn/motion/control/cbs/pairs/cached_first_contact.h>
#include <rgn/motion/control/cbs/conflict_selection/configured.h>
#include <rgn/motion/control/cbs/difference_bounds_layout.h>
#include <rgn/motion/control/cbs/earliest_departure.h>
#include <rgn/motion/control/cbs/execution_admission.h>
#include <rgn/motion/control/cbs/fixed_endpoints.h>
#include <rgn/motion/control/cbs/indexed_occupant.h>
#include <rgn/motion/control/cbs/occupancy_admission.h>
#include <rgn/motion/control/cbs/output_admission.h>
#include <rgn/motion/control/cbs/output_payload.h>
#include <rgn/motion/control/cbs/pairs/pair_cache_storage.h>
#include <rgn/motion/control/cbs/pairs/pair_contact_diagnostic.h>
#include <rgn/motion/control/cbs/pairs/pair_contact_enrichment.h>
#include <rgn/motion/control/cbs/pairs/pair_geometry.h>
#include <rgn/motion/control/cbs/pairs/pair_matching.h>
#include <rgn/motion/control/cbs/pairs/pair_witness.h>
#include <rgn/motion/control/cbs/physical_occupancy.h>
#include <rgn/motion/control/cbs/point_admission.h>
#include <rgn/motion/control/cbs/retained_capacity.h>
#include <rgn/motion/control/cbs/route_mask_storage.h>
#include <rgn/motion/control/cbs/search/algorithms.h>
#include <rgn/motion/control/cbs/search_memory.h>
#include <rgn/motion/control/cbs/time_domain.h>
#include <rgn/motion/control/cbs/trajectory_capture.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/control/cbs/relative_conflicts/boolean_storage.h>
#include <rgn/motion/control/cbs/relative_conflicts/direct_slot.h>
#include <rgn/motion/control/cbs/relative_conflicts/key_layout_selection.h>
#include <rgn/motion/control/reservation/candidate_validation.h>
#include <rgn/motion/control/cbs/execution_control.h>
#include <rgn/motion/control/cbs/search/contract.h>
#include <rgn/motion/control/cbs/domains/options.h>
#include <rgn/motion/control/cbs/domains/relative.h>
#include <rgn/motion/control/cbs/scheduler.h>
#include <rgn/motion/control/cbs/search/kernel.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/coordination/reservation_conflict_cache.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>

#include <cstddef>
#include <functional>
#include <optional>
#include <shared_mutex>
#include <span>
#include <type_traits>
#include <vector>

#include "rgn/motion/control/navigation_reservation_catalog.h"
#include "rgn/motion/control/reservation/candidate_view.h"
#include "rgn/motion/control/cbs/relative_bands/delay_bands.h"
#include "rgn/motion/control/reservation/departure/options.h"

namespace rgn {
NavigationReservationRecovery coordination_detail::ReservationCbsScheduler::preview(
    const NavigationReservations& table,
    motion_detail::ReservationCandidateView agents,
    std::vector<std::size_t>* selectedRoutes,
    NavigationReservationCbsMetrics& metrics,
    const NavigationReservationRecoverySettings& recovery,
    const NavigationReservationCbsSettings& settings,
    const QueryControl& control,
    const std::function<PathStatus()>& admissionControl) {
    NavigationReservationRecovery result;
    if (!settings.valid()
        || (control.memoryBudget && settings.execution.memoryBudget
            && control.memoryBudget != settings.execution.memoryBudget))
        return result;
    motion_detail::checkCbsExecution(control, settings);
    std::shared_lock lock(table.mutex_);
    const NavigationReservationInfo stamp{
        table.revision_, table.seconds_, table.reservations_.size(), table.pointCount_};
    coordination_detail::CbsSearchMemory searchMemory(control, settings, metrics.peakAdmittedBytes);
    auto* memory = &searchMemory.resource();
    auto& admitted = metrics.highLevelAdmissions;
    const coordination_detail::CbsExecutionAdmission expand(
        control, settings, admissionControl, metrics.expansions);
    if (const auto invalid = motion_detail::invalidReservationCandidates(
            table, agents, recovery, stamp, memory, expand))
        return *invalid;
    const auto window =
        coordination_detail::cbsDelayWindow(table.settings_, recovery, agents.size());
    if (!window)
        return result;
    const auto admittedHorizon =
        coordination_detail::cbsRouteHorizon(agents, stamp.seconds, *window, expand);
    if (!admittedHorizon)
        return result;
    const auto delaySteps = window->steps;
    const auto quantum = window->quantum;
    const auto horizon = *admittedHorizon;
    if (const auto conflict = coordination_detail::cbsFixedEndpointConflict(
            agents, recovery.trackingMargin, stamp.seconds, horizon, expand)) {
        ++metrics.conflictWitnesses;
        result.status = PathStatus::noPath;
        result.conflict = *conflict;
        return result;
    }
    const auto retained = coordination_detail::captureCbsRetainedCapacity(
        agents, table.reservations_, table.settings_, recovery.maximumPoints, memory);
    const auto maximumPoints = retained.maximumPoints;
    coordination_detail::ReservationConflictCache cache(
        memory, settings.maximumNodes, settings.maximumBytes);
    const coordination_detail::CbsCachedFirstContact cachedConflict(cache);
    const auto captured = coordination_detail::captureCbsTrajectories(
        agents, table.reservations_, retained, memory, expand);
    using Option = motion_detail::ReservationDepartureOption;
    const coordination_detail::CbsPairGeometry pairGeometry{
        agents, captured, quantum, horizon, recovery.trackingMargin};
    const auto indexed = [&](std::size_t agent, Option option) {
        return pairGeometry.view(agent, option);
    };
    const coordination_detail::CbsPhysicalOccupancy occupancy(
        agents,
        std::span<const coordination_detail::CbsIndexedOccupant>(captured.obstacles),
        recovery.trackingMargin,
        indexed,
        cachedConflict,
        expand);
    const auto acceptDeparture =
        [&](std::size_t agent,
            Option option,
            std::span<const coordination_detail::CbsFixedOccupancy> fixed) {
            return coordination_detail::acceptCbsOccupancy(
                occupancy, agent, option, fixed, metrics, result);
        };
    const coordination_detail::CbsEarliestDeparture earliest(
        agents, recovery, delaySteps, quantum, acceptDeparture, expand);
    const coordination_detail::CbsArrivalCost cost(agents, quantum, stamp.seconds);
    const auto pairConflict = [&](std::size_t a, Option first, std::size_t b, Option second) {
        return coordination_detail::testCbsPairContact(
            pairGeometry, a, first, b, second, cachedConflict, expand, metrics, result);
    };
    const coordination_detail::CbsPointAdmission validateNode(agents, maximumPoints);
    coordination_detail::CbsSearchContext context{agents.size(),
                                                  settings.maximumNodes,
                                                  admitted,
                                                  memory,
                                                  earliest,
                                                  pairConflict,
                                                  cost,
                                                  expand,
                                                  validateNode};
    coordination_detail::CbsSearchResult solved(memory);
    const coordination_detail::CbsConfiguredConflictSelector conflictSelection(settings);
    if (const auto admission = coordination_detail::ReservationDelayBands::admit(
            agents, delaySteps, quantum, horizon, stamp.seconds, expand)) {
        solved = coordination_detail::withCbsRelativeConflictKeyLayout(
            agents.size(),
            retained.maximumRoutes,
            [&]<class KeyLayout>(std::type_identity<KeyLayout>) {
                coordination_detail::ReservationRelativeConflictStorage<
                    coordination_detail::CbsDirectRelativeConflictSlot,
                    KeyLayout>
                    relativeConflicts(settings.maximumNodes, settings.maximumBytes, memory);
                const coordination_detail::CbsPairWitness contactWitness(cachedConflict);
                const coordination_detail::CbsPairContactEnrichment enrich(
                    pairGeometry, delaySteps, expand);
                const auto witness = [&](std::size_t a,
                                         Option first,
                                         std::size_t b,
                                         Option second) {
                    return coordination_detail::testCbsPairContact(
                        pairGeometry, a, first, b, second, contactWitness, expand, metrics, result);
                };
                auto relativeContext = context.withConflict(
                    [&](std::size_t a, Option first, std::size_t b, Option second) {
                        return relativeConflicts.conflict(
                            a, first, b, second, witness, expand, enrich);
                    });
                const auto runRelative = [&]<class Matching>(const Matching& matching) {
                    return coordination_detail::withCbsRouteMaskStorage(
                        retained.maximumRoutes, [&]<class RouteMasks>(const RouteMasks&) {
                            return coordination_detail::withCbsDifferenceBoundsLayout(
                                delaySteps, [&]<class Layout>(const Layout&) {
                                    return coordination_detail::withCbsPairCacheStorage(
                                        agents.size(),
                                        [&]<class CacheStorage>(std::type_identity<CacheStorage>) {
                                            coordination_detail::
                                                ReservationCbsRelativeStorageDomain<Layout,
                                                                                    Matching,
                                                                                    RouteMasks,
                                                                                    CacheStorage>
                                                    domain(agents, delaySteps, memory, matching);
                                            return coordination_detail::
                                                searchConfiguredReservationCbs(relativeContext,
                                                                               domain,
                                                                               conflictSelection,
                                                                               settings);
                                        });
                                });
                        });
                };
                return coordination_detail::withCbsPairMatching(*admission, runRelative);
            });
    } else
        solved.status = coordination_detail::CbsSearchStatus::restartGeneral;
    if (solved.status == coordination_detail::CbsSearchStatus::restartGeneral) {
        // Search scratch is destroyed and its live byte charges released. The same PMR ledgers,
        // recorded peak, work and node admissions remain; forbidden reclamation disables
        // host eviction callbacks under participant locks, not ordinary deallocation.
        coordination_detail::ReservationCbsOptionDomain domain;
        solved = coordination_detail::searchConfiguredReservationCbs(
            context, domain, conflictSelection, settings);
    }
    if (solved.status != coordination_detail::CbsSearchStatus::success) {
        result.status = PathStatus::noPath;
        return result;
    }
    const auto trajectories = coordination_detail::makeCbsOutputTrajectories(
        agents, solved.options, quantum, horizon, memory);
    const auto outputAdmission = coordination_detail::admitCbsOutput(agents.size(),
                                                                     trajectories.pointCount,
                                                                     selectedRoutes != nullptr,
                                                                     searchMemory.localBudget(),
                                                                     searchMemory.sharedBudget(),
                                                                     metrics.peakAdmittedBytes);
    coordination_detail::writeCbsOutput(
        agents, solved.options, trajectories, outputAdmission, result.schedules, selectedRoutes);
    motion_detail::checkCbsExecution(control, settings);
    result.status = PathStatus::success;
    metrics.totalArrivalSeconds = solved.cost;
    result.conflict = {};
    return result;
}
} // namespace rgn
