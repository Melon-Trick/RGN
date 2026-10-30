#pragma once
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/planning/coordination/navigation_reservations.h>

#include <exception>
#include <iostream>
#include <random>
#include <stdexcept>

#include "cbs_physical_catalog_oracle_fixture.h"
namespace cbs_test {
template <std::size_t Routes>
bool physicalOptimalityCase(unsigned trial,
                            std::mt19937& random,
                            const NavigationReservationCbsSettings& configuration) {
    auto table = std::make_shared<NavigationReservations>(
        NavigationReservationSettings{}.agents(8).points(4096).delayStep(.5).delaySteps(4));
    if (table->advance(1, 0) != ReservationStatus::success)
        throw std::runtime_error("clock");
    const PhysicalCatalogInputs<Routes> inputs(trial, random, table);
    const double best = PhysicalCatalogOracle<Routes>(inputs).optimum();
    const std::array<NavigationPreparedReservationCatalog, 3> agents{
        {{inputs.storage[0]}, {inputs.storage[1]}, {inputs.storage[2]}}};
    const auto recovery = NavigationReservationRecoverySettings{}
                              .step(.25F)
                              .steps(4096)
                              .points(4096)
                              .margin(0)
                              .hold(1)
                              .delay(!inputs.simultaneous)
                              .cbs();
    auto search = configuration;
    const auto result = previewCbsReservationCatalog(
        *table, agents, recovery, search.nodes(4096).expansions(1000000));

    const bool feasible =
        verifyPhysicalCatalogObjective(result, best, search.maximumObjectiveFactor, trial);
    if (feasible)
        verifyPhysicalCatalogSafety(result);
    if (table->info().agents != 0)
        throw std::runtime_error("catalog preview published a group");
    return feasible;
}
template <std::size_t Routes>
int verifyOptimality(const NavigationReservationCbsSettings& configuration = {}) {
    try {
        // NOLINTNEXTLINE(bugprone-random-generator-seed): replay the identical exhaustive corpus.
        std::mt19937 random(0x1188CU);
        std::size_t feasible{};
        for (unsigned trial = 0; trial < 256; ++trial)
            feasible += physicalOptimalityCase<Routes>(trial, random, configuration);
        std::cout << "PASS256 catalogues," << (Routes * 5) * (Routes * 5) * (Routes * 5)
                  << " assignments each,feasible=" << feasible
                  << ", objective_factor=" << configuration.maximumObjectiveFactor << "\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
} // namespace cbs_test
