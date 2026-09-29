#pragma once
#include <beyond_the_stars/motion/control/navigation_reservation_catalog.h>
#include <beyond_the_stars/planning/coordination/continuous_reservation_collision.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <memory>
#include <random>
#include <stdexcept>
#include <vector>
namespace cbs_test {
using namespace beyond_the_stars;
using Points = std::vector<NavigationTimedPoint>;
inline Points shifted(const Points& raw, double delay, double horizon) {
    Points result;
    if (delay > 0)
        result.push_back(raw.front());
    for (const auto& point : raw)
        result.push_back({point.position, point.seconds + delay});
    result.back().seconds = horizon;
    return result;
}
inline bool conflict(const Points& a, const Points& b) {
    for (std::size_t i = 1; i < a.size(); ++i)
        for (std::size_t j = 1; j < b.size(); ++j)
            if (coordination_detail::firstConflict(a[i - 1], a[i], b[j - 1], b[j], .25))
                return true;
    return false;
}
template <std::size_t Routes>
int verifyOptimality() {
    try {
        // NOLINTNEXTLINE(bugprone-random-generator-seed): replay the identical exhaustive corpus.
        std::mt19937 random(0x1188CU);
        std::size_t feasible{};
        for (unsigned trial = 0; trial < 256; ++trial) {
            const bool simultaneous = trial % 16 == 0;
            auto table = std::make_shared<NavigationReservations>(
                NavigationReservationSettings{}.agents(8).points(4096).delayStep(.5).delaySteps(4));
            if (table->advance(1, 0) != ReservationStatus::success)
                throw std::runtime_error("clock");
            const std::array starts{Vec3{-2, 0, 0}, Vec3{0, -2, 0}, Vec3{2, 2, 0}};
            const std::array goals{Vec3{2, 0, 0}, Vec3{0, 2, 0}, Vec3{-2, -2, 0}};
            std::array<std::vector<NavigationPreparedReservation>, 3> storage;
            double horizon{};
            for (std::size_t a = 0; a < 3; ++a)
                for (std::size_t route = 0; route < Routes; ++route) {
                    NavigationPreparedReservation f;
                    f.execution.source(table).owner(1, a + 1).body(.125F);
                    f.canWait = Routes > 1 || (trial + a) % 7 != 0;
                    f.observed.position = starts[a];
                    f.schedule.status = PathStatus::success;
                    f.schedule.steps = 16;
                    f.schedule.terminal.position = goals[a];
                    const double end =
                        simultaneous ? 2. : 2. + static_cast<double>(random() % 5) * .5;
                    const float x = static_cast<float>(static_cast<int>(random() % 5) - 2) * .25F;
                    const float y = static_cast<float>(static_cast<int>(random() % 5) - 2) * .25F;
                    const Vec3 mid =
                        (Routes == 1 || route > 0) && !simultaneous ? Vec3{x, y, 0} : Vec3{};
                    f.schedule.points = {
                        {starts[a], 0}, {mid, end * .5}, {goals[a], end}, {goals[a], end + 1}};
                    horizon = std::max(horizon, end + 3);
                    storage[a].push_back(std::move(f));
                }
            std::array<std::array<Points, Routes * 5>, 3> paths;
            std::array<std::array<double, Routes * 5>, 3> costs;
            for (std::size_t a = 0; a < 3; ++a)
                for (std::size_t option = 0; option < Routes * 5; ++option) {
                    const auto route = option / 5, tick = simultaneous || !storage[a][0].canWait
                                                              ? std::size_t{0}
                                                              : option % 5;
                    const auto& raw = storage[a][route].schedule.points;
                    paths[a][option] = shifted(raw, static_cast<double>(tick) * .5, horizon);
                    costs[a][option] = raw[raw.size() - 2].seconds + static_cast<double>(tick) * .5;
                }
            double best = std::numeric_limits<double>::infinity();
            for (std::size_t a = 0; a < Routes * 5; ++a)
                for (std::size_t b = 0; b < Routes * 5; ++b) {
                    if (conflict(paths[0][a], paths[1][b]))
                        continue;
                    for (std::size_t c = 0; c < Routes * 5; ++c) {
                        if (conflict(paths[0][a], paths[2][c])
                            || conflict(paths[1][b], paths[2][c]))
                            continue;
                        best = std::min(best, costs[0][a] + costs[1][b] + costs[2][c]);
                    }
                }
            const std::array<NavigationPreparedReservationCatalog, 3> agents{
                {{storage[0]}, {storage[1]}, {storage[2]}}};
            const auto recovery = NavigationReservationRecoverySettings{}
                                      .step(.25F)
                                      .steps(4096)
                                      .points(4096)
                                      .margin(0)
                                      .hold(1)
                                      .delay(!simultaneous)
                                      .cbs();
            const auto result = previewCbsReservationCatalog(
                *table,
                agents,
                recovery,
                NavigationReservationCbsSettings{}.nodes(4096).expansions(1000000));
            if (std::isfinite(best)) {
                ++feasible;
                if (result.recovery.status != PathStatus::success
                    || result.metrics.totalArrivalSeconds != best) {
                    std::cerr << "trial=" << trial
                              << " status=" << static_cast<int>(result.recovery.status)
                              << " expected=" << best
                              << " actual=" << result.metrics.totalArrivalSeconds
                              << " nodes=" << result.metrics.highLevelAdmissions
                              << " work=" << result.metrics.expansions << '\n';
                    throw std::runtime_error("lost feasibility or minimum objective");
                }
            } else if (result.recovery.status != PathStatus::noPath)
                throw std::runtime_error("unsatisfiable catalog accepted");
        }
        std::cout << "PASS256 catalogues," << (Routes * 5) * (Routes * 5) * (Routes * 5)
                  << " assignments each,feasible=" << feasible << ", optimum exact\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}

} // namespace cbs_test
