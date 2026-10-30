#pragma once
#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/planning/coordination/continuous_reservation_collision.h>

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
using namespace rgn;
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
inline bool conflict(const Points& a, const Points& b, double radius = .25) {
    for (std::size_t i = 1; i < a.size(); ++i)
        for (std::size_t j = 1; j < b.size(); ++j)
            if (coordination_detail::firstConflict(a[i - 1], a[i], b[j - 1], b[j], radius))
                return true;
    return false;
}
// Catalog input generation retains the historical random-call order and bodies.
template <std::size_t Routes>
struct PhysicalCatalogInputs {
    std::array<std::vector<NavigationPreparedReservation>, 3> storage;
    double horizon{};
    bool simultaneous;
    PhysicalCatalogInputs(unsigned trial,
                          std::mt19937& random,
                          const std::shared_ptr<NavigationReservations>& table)
        : simultaneous(trial % 16 == 0) {
        const std::array starts{Vec3{-2, 0, 0}, Vec3{0, -2, 0}, Vec3{2, 2, 0}};
        const std::array goals{Vec3{2, 0, 0}, Vec3{0, 2, 0}, Vec3{-2, -2, 0}};
        for (std::size_t a = 0; a < 3; ++a)
            for (std::size_t route = 0; route < Routes; ++route) {
                NavigationPreparedReservation f;
                f.execution.source(table).owner(1, a + 1).body(.125F);
                f.canWait = Routes > 1 || (trial + a) % 7 != 0;
                f.observed.position = starts[a];
                f.schedule.status = PathStatus::success;
                f.schedule.steps = 16;
                f.schedule.terminal.position = goals[a];
                const double end = simultaneous ? 2. : 2. + static_cast<double>(random() % 5) * .5;
                const float x = static_cast<float>(static_cast<int>(random() % 5) - 2) * .25F;
                const float y = static_cast<float>(static_cast<int>(random() % 5) - 2) * .25F;
                const Vec3 mid =
                    (Routes == 1 || route > 0) && !simultaneous ? Vec3{x, y, 0} : Vec3{};
                f.schedule.points = {
                    {starts[a], 0}, {mid, end * .5}, {goals[a], end}, {goals[a], end + 1}};
                horizon = std::max(horizon, end + 3);
                storage[a].push_back(std::move(f));
            }
    }
};
// Independent finite enumeration; no search or selected-route metric supplies best.
template <std::size_t Routes>
struct PhysicalCatalogOracle {
    std::array<std::array<Points, Routes * 5>, 3> paths;
    std::array<std::array<double, Routes * 5>, 3> costs;
    std::array<double, 3> radii;
    explicit PhysicalCatalogOracle(const PhysicalCatalogInputs<Routes>& inputs) {
        const auto& storage = inputs.storage;
        const bool simultaneous = inputs.simultaneous;
        const double horizon = inputs.horizon;
        for (std::size_t a = 0; a < radii.size(); ++a)
            radii[a] = storage[a][0].execution.radius;
        for (std::size_t a = 0; a < 3; ++a)
            for (std::size_t option = 0; option < Routes * 5; ++option) {
                const auto route = option / 5, tick = simultaneous || !storage[a][0].canWait
                                                          ? std::size_t{0}
                                                          : option % 5;
                const auto& raw = storage[a][route].schedule.points;
                paths[a][option] = shifted(raw, static_cast<double>(tick) * .5, horizon);
                costs[a][option] = raw[raw.size() - 2].seconds + static_cast<double>(tick) * .5;
            }
    }
    double optimum() const {
        double best = std::numeric_limits<double>::infinity();
        for (std::size_t a = 0; a < Routes * 5; ++a)
            for (std::size_t b = 0; b < Routes * 5; ++b) {
                if (conflict(paths[0][a], paths[1][b], radii[0] + radii[1]))
                    continue;
                for (std::size_t c = 0; c < Routes * 5; ++c) {
                    if (conflict(paths[0][a], paths[2][c], radii[0] + radii[2])
                        || conflict(paths[1][b], paths[2][c], radii[1] + radii[2]))
                        continue;
                    best = std::min(best, costs[0][a] + costs[1][b] + costs[2][c]);
                }
            }

        return best;
    }
};
inline bool verifyPhysicalCatalogObjective(const NavigationReservationCatalogRecovery& result,
                                           double best,
                                           double factor,
                                           unsigned trial) {
    if (std::isfinite(best)) {
        if (result.recovery.status != PathStatus::success
            || result.metrics.totalArrivalSeconds < best
            || result.metrics.totalArrivalSeconds > best * factor) {
            std::cerr << "trial=" << trial << " status=" << static_cast<int>(result.recovery.status)
                      << " expected=" << best << " actual=" << result.metrics.totalArrivalSeconds
                      << " nodes=" << result.metrics.highLevelAdmissions
                      << " work=" << result.metrics.expansions << '\n';
            throw std::runtime_error("lost feasibility or minimum objective");
        }
    } else if (result.recovery.status != PathStatus::noPath)
        throw std::runtime_error("unsatisfiable catalog accepted");

    return std::isfinite(best);
}
inline void verifyPhysicalCatalogSafety(const NavigationReservationCatalogRecovery& result) {
    const auto& schedules = result.recovery.schedules;
    for (std::size_t a = 0; a < schedules.size(); ++a)
        for (std::size_t b = 0; b < a; ++b)
            if (conflict(schedules[a].points, schedules[b].points))
                throw std::runtime_error(
                    "selected physical schedules contain a swept-body conflict");
}
} // namespace cbs_test
