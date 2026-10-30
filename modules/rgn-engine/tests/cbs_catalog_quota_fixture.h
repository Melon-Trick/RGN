#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/navigation_reservation_catalog.h>

#include <array>
#include <concepts>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace cbs_test {
// Borrow the existing forecast factory synchronously; each returned forecast is
// owned by the fixture and shares its table. No factory/callback escapes.
template <class Factory>
concept CatalogQuotaForecastFactory =
    requires(const Factory& factory, const std::shared_ptr<rgn::NavigationReservations>& table) {
        {
            factory(table, std::uint64_t{}, float{}, bool{}, bool{})
        } -> std::same_as<rgn::NavigationPreparedReservation>;
    };

struct CatalogQuotaWorld {
    std::shared_ptr<rgn::NavigationReservations> table;
    std::array<std::vector<rgn::NavigationPreparedReservation>, 2> routes;
};

template <CatalogQuotaForecastFactory Factory>
CatalogQuotaWorld
makeCatalogQuotaWorld(const Factory& factory, float scale, bool turn, bool reverse, float radius) {
    using namespace rgn;
    CatalogQuotaWorld result;
    result.table = std::make_shared<NavigationReservations>(
        NavigationReservationSettings{}.agents(256).points(65536).delaySteps(32));
    if (result.table->advance(1, 0) != ReservationStatus::success)
        throw std::runtime_error("catalog quota clock");
    result.routes[0] = {factory(result.table, 1, 0, false, false),
                        factory(result.table, 1, 0, false, true)};
    result.routes[1] = {factory(result.table, 2, 0, true, false)};
    const auto transform = [&](Vec3 point) {
        return turn ? Vec3{-point.y * scale + 3 * scale,
                           point.x * scale - 4 * scale,
                           point.z * scale}
                    : Vec3{point.x * scale, point.y * scale, point.z * scale};
    };
    for (auto& catalog : result.routes)
        for (auto& route : catalog) {
            route.execution.radius = radius * scale;
            route.observed.position = transform(route.observed.position);
            route.schedule.terminal.position = transform(route.schedule.terminal.position);
            for (auto& point : route.schedule.points)
                point.position = transform(point.position);
        }
    if (reverse)
        std::swap(result.routes[0], result.routes[1]);
    return result;
}

template <CatalogQuotaForecastFactory Factory>
void catalogQuota(const Factory& factory) {
    using namespace rgn;
    // Complete support preparation now resolves this catalog at the root even
    // with a single admission. Preserve the original two/three-credit cases too.
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true})
            for (bool reverse : {false, true})
                for (float radius : {.1F, .2F})
                    for (std::size_t cap : {1U, 2U, 3U}) {
                        const auto world =
                            makeCatalogQuotaWorld(factory, scale, turn, reverse, radius);
                        const std::array<NavigationPreparedReservationCatalog, 2> agents{
                            {{world.routes[0]}, {world.routes[1]}}};
                        auto recovery = NavigationReservationRecoverySettings{}
                                            .step(.03125F)
                                            .margin(0)
                                            .steps(4096)
                                            .points(65536)
                                            .agents(256)
                                            .hold(1)
                                            .delay()
                                            .cbs();
                        auto ledger = std::make_shared<RetainedMemoryBudget>(4 * 1024 * 1024);
                        auto limits = NavigationReservationCbsSettings{}
                                          .memory(ledger)
                                          .expansions(4000000)
                                          .nodes(cap);
                        const auto preview =
                            previewCbsReservationCatalog(*world.table, agents, recovery, limits);
                        if (preview.recovery.status != PathStatus::success
                            || preview.metrics.highLevelAdmissions == 0
                            || preview.metrics.highLevelAdmissions > cap
                            || preview.metrics.highLevelAdmissions > 2
                            || preview.metrics.totalArrivalSeconds != 6
                            || preview.selectedRoutes
                                   != std::vector<std::size_t>{reverse ? 0U : 1U,
                                                               reverse ? 1U : 0U})
                            throw std::runtime_error(
                                "infeasible catalog branches consumed the original node quota");
                        if (world.table->info().agents != 0 || ledger->used() != 0)
                            throw std::runtime_error("catalog quota preview published or leaked");
                    }
}
} // namespace cbs_test
