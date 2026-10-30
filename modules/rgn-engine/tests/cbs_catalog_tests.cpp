#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/motion/control/navigation_reservation_cbs_budget.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

#include "cbs_catalog_quota_fixture.h"
#include "rgn/framework/memory/retained_memory_budget.h"
#include "rgn/motion/control/navigation_cbs_reservations.h"
#include "rgn/motion/control/navigation_reservation_recovery.h"
#include "rgn/planning/coordination/navigation_reservations.h"
#include "rgn/planning/core/navigation_pathing_types.h"

using namespace rgn;
namespace {
void require(bool value, const char* why) {
    if (!value)
        throw std::runtime_error(why);
}
NavigationPreparedReservation forecast(const std::shared_ptr<NavigationReservations>& table,
                                       std::uint64_t owner,
                                       float offset,
                                       bool reverse,
                                       bool detour) {
    const float sign = reverse ? -1.F : 1.F;
    NavigationPreparedReservation result;
    result.execution.source(table).owner(1, owner).body(.1F);
    result.observed.position = {-2 * sign, offset, 0};
    result.schedule.status = PathStatus::success;
    result.schedule.terminal.position = {2 * sign, offset, 0};
    if (detour)
        result.schedule.points = {{{-2 * sign, offset, 0}, 0},
                                  {{-2 * sign, offset + 2, 0}, 1},
                                  {{2 * sign, offset + 2, 0}, 3},
                                  {{2 * sign, offset, 0}, 4},
                                  {{2 * sign, offset, 0}, 5}};
    else
        result.schedule.points = {
            {{-2 * sign, offset, 0}, 0}, {{2 * sign, offset, 0}, 2}, {{2 * sign, offset, 0}, 3}};
    result.schedule.steps = 160;
    return result;
}
void catalog(bool reverse, std::size_t pairs) {
    auto table = std::make_shared<NavigationReservations>(
        NavigationReservationSettings{}.agents(256).points(65536).delaySteps(32));
    require(table->advance(1, 0) == ReservationStatus::success, "catalog clock");
    auto recovery = NavigationReservationRecoverySettings{}
                        .step(.03125F)
                        .margin(0)
                        .steps(4096)
                        .points(65536)
                        .agents(256)
                        .hold(1)
                        .delay()
                        .cbs();
    std::vector<std::vector<NavigationPreparedReservation>> storage;
    storage.reserve(pairs * 2);
    for (std::size_t pair = 0; pair < pairs; ++pair) {
        const auto offset = static_cast<float>(pair) * 8;
        storage.push_back({forecast(table, pair * 2 + 1, offset, reverse, false),
                           forecast(table, pair * 2 + 1, offset, reverse, true)});
        storage.push_back({forecast(table, pair * 2 + 2, offset, !reverse, false)});
    }
    std::vector<NavigationPreparedReservationCatalog> agents;
    agents.reserve(storage.size());
    for (const auto& routes : storage)
        agents.push_back({routes});
    const std::array fixed{storage[0][0], storage[1][0]};
    require(previewCbsMotionReservations(*table, fixed, recovery).status == PathStatus::noPath,
            "fixed head-on routes cannot exchange without a geometric alternative");
    auto ledger = std::make_shared<RetainedMemoryBudget>(4 * 1024 * 1024);
    auto limits = NavigationReservationCbsSettings{}.memory(ledger).expansions(4000000);
    const auto preview = previewCbsReservationCatalog(*table, agents, recovery, limits);
    std::cout << "preview agents=" << agents.size()
              << " status=" << static_cast<int>(preview.recovery.status)
              << " admissions=" << preview.metrics.highLevelAdmissions
              << " expansions=" << preview.metrics.expansions
              << " bytes=" << preview.metrics.peakAdmittedBytes << '\n';
    require(preview.recovery.status == PathStatus::success
                && preview.selectedRoutes.size() == agents.size() && table->info().agents == 0,
            "catalog preview selects geometric routes without mutation");
    for (std::size_t pair = 0; pair < pairs; ++pair)
        require(preview.selectedRoutes[pair * 2] == 1 && preview.selectedRoutes[pair * 2 + 1] == 0,
                "only the available physical bypass resolves each head-on conflict");
    if (pairs <= 8) {
        auto automatic = limits;
        automatic.budget(NavigationReservationCbsBudgetMode::timeAndMemory)
            .nodes(0)
            .expansions(0)
            .seconds(5);
        const auto dynamic = previewCbsReservationCatalog(*table, agents, recovery, automatic);
        require(dynamic.recovery.status == PathStatus::success
                    && dynamic.selectedRoutes == preview.selectedRoutes
                    && dynamic.metrics.totalArrivalSeconds == preview.metrics.totalArrivalSeconds
                    && dynamic.metrics.peakAdmittedBytes <= automatic.maximumBytes
                    && ledger->used() == 0 && table->info().agents == 0,
                "automatic budget preserves catalog optimum, ownership and memory");
        automatic.bytes(1);
        require(previewCbsReservationCatalog(*table, agents, recovery, automatic).recovery.status
                        == PathStatus::budgetExceeded
                    && ledger->used() == 0,
                "automatic still refuses admitted-memory exhaustion");
    }
    const auto published = publishCbsReservationCatalog(*table, agents, recovery, limits);
    require(published.recovery.status == PathStatus::success
                && published.selectedRoutes == preview.selectedRoutes
                && table->info().agents == pairs * 2,
            "all selected physical schedules publish atomically");
    // Every direct route has complete noPath evidence against its sole opposing
    // route. Preparation removes them all before the root enters the frontier.
    require(published.metrics.highLevelAdmissions == 1
                && published.metrics.conflictWitnesses >= pairs && published.metrics.expansions > 0
                && published.metrics.peakAdmittedBytes > 0
                && published.metrics.peakAdmittedBytes <= limits.maximumBytes
                && published.metrics.totalArrivalSeconds == static_cast<double>(pairs) * 6
                && ledger->used() == 0,
            "catalog reports actual search work and releases transient admission");
    const auto old = table->info();
    require(publishCbsReservationCatalog(
                *table, agents, recovery, NavigationReservationCbsSettings{}.bytes(1))
                        .recovery.status
                    == PathStatus::budgetExceeded
                && table->info().agents == old.agents && table->info().points == old.points,
            "catalog byte failure retains the group");
    storage[0][1].execution.radius += .1F;
    require(previewCbsReservationCatalog(*table, agents, recovery).recovery.status
                == PathStatus::invalidRequest,
            "route alternatives cannot change an agent's physical envelope");
    storage[0][1].execution.radius = storage[0][0].execution.radius;
    storage[0][1].schedule.terminal.position.x += .125F;
    auto& alternativePoints = storage[0][1].schedule.points;
    alternativePoints.back().position = storage[0][1].schedule.terminal.position;
    alternativePoints[alternativePoints.size() - 2].position = alternativePoints.back().position;
    require(previewCbsReservationCatalog(*table, agents, recovery, limits).recovery.status
                == PathStatus::invalidRequest,
            "standalone alternatives require exact destinations by default");
    agents[0].destination =
        NavigationReservationDestination{storage[0][0].schedule.terminal.position, .1F};
    require(previewCbsReservationCatalog(*table, agents, recovery, limits).recovery.status
                == PathStatus::invalidRequest,
            "an explicit destination region rejects an out-of-tolerance terminal");
    agents[0].destination->tolerance = .25F;
    require(previewCbsReservationCatalog(*table, agents, recovery, limits).recovery.status
                == PathStatus::success,
            "existing arrival region admits physically distinct terminals without retiming them");
    std::cout << "physical catalog agents=" << pairs * 2 << " reverse=" << reverse << '\n';
}
} // namespace
int main() {
    try {
        cbs_test::catalogQuota(forecast);
        for (const auto pairs : {std::size_t{1}, std::size_t{8}, std::size_t{32}, std::size_t{64}})
            for (bool reverse : {false, true})
                catalog(reverse, pairs);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
