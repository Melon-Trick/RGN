#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/cbs/arrival_objective.h>
#include <rgn/motion/control/cbs/conflict_selection/configured.h>
#include <rgn/motion/control/cbs/domain_composition.h>
#include <rgn/motion/control/cbs/domains/options.h>
#include <rgn/motion/control/cbs/earliest_departure.h>
#include <rgn/motion/control/cbs/execution_admission.h>
#include <rgn/motion/control/cbs/occupancy_admission.h>
#include <rgn/motion/control/cbs/pairs/cached_first_contact.h>
#include <rgn/motion/control/cbs/pairs/pair_contact_diagnostic.h>
#include <rgn/motion/control/cbs/pairs/pair_contact_enrichment.h>
#include <rgn/motion/control/cbs/pairs/pair_geometry.h>
#include <rgn/motion/control/cbs/pairs/pair_witness.h>
#include <rgn/motion/control/cbs/physical_occupancy.h>
#include <rgn/motion/control/cbs/point_admission.h>
#include <rgn/motion/control/cbs/retained_capacity.h>
#include <rgn/motion/control/cbs/search/algorithms.h>
#include <rgn/motion/control/cbs/search/contract.h>
#include <rgn/motion/control/cbs/search/kernel.h>
#include <rgn/motion/control/cbs/search_memory.h>
#include <rgn/motion/control/cbs/trajectory_capture.h>
#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/motion/control/navigation_reservation_cbs_search.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/control/reservation/candidate_view.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/coordination/reservation_conflict_cache.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_failure.h>
#include <rgn/planning/core/query_options.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <random>
#include <span>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

#include "cbs_physical_catalog_oracle_fixture.h"

namespace {
using namespace rgn;
using namespace rgn::coordination_detail;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}

// Test-only reference of domain composition: reuse the common search engine,
// complete option partition and physical services, bypass relative certificates,
// representations and coupling bounds. This is not an independent CBS oracle;
// PhysicalCatalogOracle supplies independent exhaustive feasibility/objectives.
struct MinimalComposition {
    template <class Context, class Witness, class Expand, class Enrich, class Search>
    CbsSearchResult run(const CbsDomainCompositionInput&,
                        Context& context,
                        const Witness&,
                        const Expand&,
                        const Enrich&,
                        const Search& search) const {
        ReservationCbsOptionDomain domain;
        static_assert(CbsDomainSearchOperation<Search, Context, decltype(domain)>);
        return search(context, domain);
    }
};
struct Receipt {
    PathStatus status{PathStatus::invalidRequest};
    NavigationReservationCbsMetrics metrics;
    std::vector<CbsOption> options;
};
NavigationReservationRecoverySettings recovery(bool simultaneous) {
    return NavigationReservationRecoverySettings{}
        .step(.25F)
        .steps(4096)
        .points(4096)
        .margin(0)
        .hold(1)
        .delay(!simultaneous)
        .cbs();
}

// Owned test inputs emulate an immutable snapshot; all physical services and
// resource owners below are the production services. Only composition changes.
template <class Composition>
void physicalSearch(motion_detail::ReservationCandidateView agents,
                    const NavigationReservationRecoverySettings& recovered,
                    const NavigationReservationCbsSettings& settings,
                    double horizon,
                    double clock,
                    const Composition& composition,
                    CbsSearchMemory& owner,
                    Receipt& receipt) {
    auto* memory = &owner.resource();
    const QueryControl control;
    const std::function<PathStatus()> host;
    const CbsExecutionAdmission expand(control, settings, host, receipt.metrics.expansions);
    const std::array<std::pair<std::uint64_t, NavigationReservationRequest>, 0> reservations{};
    const auto retained = captureCbsRetainedCapacity(
        agents, reservations, NavigationReservationSettings{}.agents(8).points(4096), 4096, memory);
    ReservationConflictCache cache(memory, settings.maximumNodes, settings.maximumBytes);
    const CbsCachedFirstContact firstContact(cache);
    const auto captured = captureCbsTrajectories(agents, reservations, retained, memory, expand);
    const auto steps = recovered.delayDeparture ? 4U : 0U;
    const CbsPairGeometry geometry{agents, captured, .5, horizon, 0};
    const auto indexed = [&](std::size_t agent, CbsOption option) {
        return geometry.view(agent, option);
    };
    const CbsPhysicalOccupancy occupancy(
        agents, captured.obstacles, 0, indexed, firstContact, expand);
    NavigationReservationRecovery diagnostic;
    const auto accept =
        [&](std::size_t agent, CbsOption option, std::span<const CbsFixedOccupancy> fixed) {
            return acceptCbsOccupancy(occupancy, agent, option, fixed, receipt.metrics, diagnostic);
        };
    const auto conflict = [&](std::size_t a, CbsOption first, std::size_t b, CbsOption second) {
        return testCbsPairContact(
            geometry, a, first, b, second, firstContact, expand, receipt.metrics, diagnostic);
    };
    CbsSearchContext context{agents.size(),
                             settings.maximumNodes,
                             receipt.metrics.highLevelAdmissions,
                             memory,
                             CbsEarliestDeparture(agents, recovered, steps, .5, accept, expand),
                             conflict,
                             CbsArrivalCost(agents, .5, clock),
                             expand,
                             CbsPointAdmission(agents, retained.maximumPoints)};
    const CbsConfiguredConflictSelector selector(settings);
    const auto search = [&](auto& active, auto& domain) {
        return searchConfiguredReservationCbs(active, domain, selector, settings);
    };
    const CbsPairWitness contactWitness(firstContact);
    const auto witness = [&](std::size_t a, CbsOption first, std::size_t b, CbsOption second) {
        return testCbsPairContact(
            geometry, a, first, b, second, contactWitness, expand, receipt.metrics, diagnostic);
    };
    const CbsPairContactEnrichment enrich(geometry, steps, expand);
    const CbsDomainCompositionInput input{
        agents, settings, steps, retained.maximumRoutes, .5, horizon, clock};
    static_assert(CbsDomainComposition<Composition,
                                       decltype(input),
                                       decltype(context),
                                       decltype(witness),
                                       decltype(expand),
                                       decltype(enrich),
                                       decltype(search)>);
    const auto solved = composition.run(input, context, witness, expand, enrich, search);
    require(solved.status != CbsSearchStatus::restartGeneral,
            "composition exposed an incomplete restart");
    receipt.status =
        solved.status == CbsSearchStatus::success ? PathStatus::success : PathStatus::noPath;
    receipt.metrics.totalArrivalSeconds = solved.cost;
    receipt.options.assign(solved.options.begin(), solved.options.end());
}

template <std::size_t Routes, class Composition>
Receipt solve(const cbs_test::PhysicalCatalogInputs<Routes>& inputs,
              NavigationReservationCbsSettings settings,
              double clock,
              const Composition& composition) {
    Receipt receipt;
    auto shared = std::make_shared<RetainedMemoryBudget>(settings.maximumBytes);
    settings.memory(shared);
    const std::array<NavigationPreparedReservationCatalog, 3> agents{
        {{inputs.storage[0]}, {inputs.storage[1]}, {inputs.storage[2]}}};
    try {
        CbsSearchMemory owner({}, settings, receipt.metrics.peakAdmittedBytes);
        physicalSearch(motion_detail::ReservationCandidateView(agents),
                       recovery(inputs.simultaneous),
                       settings,
                       inputs.horizon,
                       clock,
                       composition,
                       owner,
                       receipt);
    } catch (const query_detail::QueryFailure& failure) {
        receipt.status = failure.status;
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        receipt.status = PathStatus::budgetExceeded;
    }
    require(shared->used() == 0, "composition retained a shared memory lease");
    require(receipt.metrics.peakAdmittedBytes <= settings.maximumBytes
                && receipt.metrics.expansions <= settings.maximumExpansions
                && receipt.metrics.highLevelAdmissions <= settings.maximumNodes,
            "composition exceeded an unchanged admission cap");
    if (receipt.status != PathStatus::success)
        require(receipt.options.empty(), "refusal exposed partial options");
    return receipt;
}

Vec3 transformed(Vec3 point, unsigned variant) {
    if (variant == 2)
        return {-point.y + 8, point.x - 4, point.z + 2};
    return variant == 3 ? point * .5F : point;
}
template <std::size_t Routes>
double vary(cbs_test::PhysicalCatalogInputs<Routes>& inputs, unsigned variant) {
    if (variant == 1) {
        std::ranges::reverse(inputs.storage);
        for (auto& routes : inputs.storage)
            std::ranges::reverse(routes);
    }
    const double clock = variant == 3 ? -4 : 0;
    for (auto& routes : inputs.storage)
        for (auto& route : routes) {
            route.observed.position = transformed(route.observed.position, variant);
            route.schedule.terminal.position =
                transformed(route.schedule.terminal.position, variant);
            if (variant == 3)
                route.execution.radius *= .5F;
            for (auto& point : route.schedule.points) {
                point.position = transformed(point.position, variant);
                point.seconds += clock;
            }
        }
    inputs.horizon += clock;
    return clock;
}

template <std::size_t Routes>
void verify(const Receipt& receipt,
            const cbs_test::PhysicalCatalogInputs<Routes>& inputs,
            const cbs_test::PhysicalCatalogOracle<Routes>& oracle,
            double optimum,
            double clock,
            double factor) {
    if (!std::isfinite(optimum)) {
        require(receipt.status == PathStatus::noPath,
                "exhaustive infeasibility disagrees with composition");
        return;
    }
    require(receipt.status == PathStatus::success && receipt.options.size() == 3,
            "feasible finite catalog was lost");
    std::array<std::size_t, 3> selected{};
    double actual{};
    for (std::size_t a = 0; a < selected.size(); ++a) {
        const auto option = receipt.options[a];
        require(option.route < Routes && option.tick <= 4
                    && (!(inputs.simultaneous || !inputs.storage[a][option.route].canWait)
                        || option.tick == 0),
                "composition selected an unsupported option");
        selected[a] = option.route * 5 + option.tick;
        actual += oracle.costs[a][selected[a]] - clock;
        for (std::size_t b = 0; b < a; ++b)
            require(!cbs_test::conflict(oracle.paths[a][selected[a]],
                                        oracle.paths[b][selected[b]],
                                        oracle.radii[a] + oracle.radii[b]),
                    "unsafe selected physical options");
    }
    require(actual == receipt.metrics.totalArrivalSeconds && actual >= optimum
                && actual <= optimum * factor,
            "composition violated the independently enumerated objective");
}

template <std::size_t Routes, class Composition>
void refusals(const cbs_test::PhysicalCatalogInputs<Routes>& inputs,
              const NavigationReservationCbsSettings& settings,
              double clock,
              const Composition& composition) {
    auto limited = settings;
    require(solve(inputs, limited.nodes(1), clock, composition).status
                == PathStatus::budgetExceeded,
            "node refusal became infeasibility");
    limited = settings;
    require(solve(inputs, limited.expansions(1), clock, composition).status
                == PathStatus::budgetExceeded,
            "work refusal became infeasibility");
    limited = settings;
    require(solve(inputs, limited.bytes(1), clock, composition).status
                == PathStatus::budgetExceeded,
            "memory refusal became infeasibility");
    QueryControl cancelled;
    cancelled.cancellationFlag = std::make_shared<std::atomic_bool>(true);
    limited = settings;
    require(solve(inputs, limited.control(cancelled), clock, composition).status
                == PathStatus::cancelled,
            "cancellation became infeasibility");
}

void row(std::ostream* output,
         unsigned trial,
         std::size_t routes,
         unsigned variant,
         double factor,
         double optimum,
         const Receipt& minimal,
         const Receipt& optimized) {
    if (!output)
        return;
    *output << trial << ',' << routes << ',' << variant << ',' << factor << ',' << optimum;
    for (const auto* receipt : {&minimal, &optimized})
        *output << ',' << static_cast<int>(receipt->status) << ','
                << receipt->metrics.totalArrivalSeconds << ',' << receipt->metrics.expansions << ','
                << receipt->metrics.highLevelAdmissions << ','
                << receipt->metrics.peakAdmittedBytes;
    *output << '\n';
}
template <std::size_t Routes>
std::size_t corpus(std::ostream* output, bool estimated) {
    auto table = std::make_shared<NavigationReservations>(
        NavigationReservationSettings{}.agents(8).points(4096).delayStep(.5).delaySteps(4));
    require(table->advance(1, 0) == ReservationStatus::success, "fixture clock");
    // NOLINTNEXTLINE(bugprone-random-generator-seed): preserve the historical exhaustive corpus.
    std::mt19937 random(0x1188CU);
    bool refusalChecked{};
    std::size_t cases{};
    for (unsigned trial = 0; trial < 96; ++trial) {
        const cbs_test::PhysicalCatalogInputs<Routes> original(trial, random, table);
        for (unsigned variant = 0; variant < 4; ++variant) {
            auto inputs = original;
            const auto clock = vary(inputs, variant);
            const cbs_test::PhysicalCatalogOracle<Routes> oracle(inputs);
            const auto optimum = oracle.optimum() - 3 * clock;
            for (auto factor : {1., 1.25, 2.}) {
                auto settings = NavigationReservationCbsSettings{}
                                    .nodes(4096)
                                    .expansions(1000000)
                                    .bytes(std::size_t{64} * 1024 * 1024)
                                    .factor(factor);
                if (estimated)
                    settings.search(NavigationReservationCbsSearchAlgorithm::estimatedArrival);
                else if (factor > 1)
                    settings.search(NavigationReservationCbsSearchAlgorithm::boundedArrival);
                const auto minimal = solve(inputs, settings, clock, MinimalComposition{});
                const auto optimized =
                    solve(inputs, settings, clock, CbsPhysicalDomainComposition{});
                verify(minimal, inputs, oracle, optimum, clock, factor);
                verify(optimized, inputs, oracle, optimum, clock, factor);
                row(output, trial, Routes, variant, factor, optimum, minimal, optimized);
                if (!refusalChecked && std::isfinite(optimum)
                    && minimal.metrics.highLevelAdmissions > 1
                    && optimized.metrics.highLevelAdmissions > 1) {
                    refusals(inputs, settings, clock, MinimalComposition{});
                    refusals(inputs, settings, clock, CbsPhysicalDomainComposition{});
                    refusalChecked = true;
                }
                ++cases;
            }
        }
    }
    require(refusalChecked && table->info().agents == 0,
            "refusals unverified or preview published");
    return cases;
}
} // namespace

int main(int argc, char** argv) {
    try {
        std::ofstream output;
        const bool estimated = argc > 1 && std::string_view(argv[argc - 1]) == "--ees";
        const bool write = argc > 1 && std::string_view(argv[1]) != "--ees";
        if (write) {
            output.open(argv[1]);
            require(output.good(), "cannot open comparison receipt");
            output
                << "trial,routes,variant,factor,optimum,minimal_status,minimal_cost,minimal_work,"
                   "minimal_nodes,minimal_peak,optimized_status,optimized_cost,optimized_work,"
                   "optimized_nodes,optimized_peak\n";
        }
        auto* rows = write ? &output : nullptr;
        const auto cases =
            corpus<1>(rows, estimated) + corpus<2>(rows, estimated) + corpus<4>(rows, estimated);
        require(!rows || output.good(), "comparison receipt write failed");
        std::cout << "minimal_composition_pairs=" << cases
                  << " guidance=" << (estimated ? "ees" : "configured")
                  << " oracle=passed physical_safety=passed"
                     " refusals=24 shared_leases=released\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
