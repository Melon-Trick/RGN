#pragma once
#include <rgn/planning/coordination/contact_ranges/full_range.h>
#include <rgn/planning/coordination/contact_ranges/overlap_window.h>
#include <rgn/planning/coordination/reservation_trajectory_index.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <memory_resource>
#include <stdexcept>
#include <vector>

namespace cbs_test::nonuniform_index {
using Points = std::vector<rgn::NavigationTimedPoint>;
using Index = rgn::coordination_detail::ReservationTrajectoryIndex;

inline Points
forecast(std::size_t count, std::uint32_t& state, float scale, double origin, bool quadratic) {
    const auto sample = [&] {
        state = state * 1664525U + 1013904223U;
        return static_cast<float>((state >> 16U) % 33U) * .125F - 2.F;
    };
    Points points;
    for (std::size_t i = 0; i < count; ++i) {
        const double fraction = double(i) / double(count - 1);
        points.push_back({{sample() * scale, sample() * scale, sample() * scale},
                          origin + 4. * (quadratic ? fraction * fraction : fraction)});
    }
    points.back().position = points[points.size() - 2].position;
    return points;
}

inline Points materialize(const Points& points, double delay, double horizon, bool held) {
    Points shifted;
    if (delay > 0)
        shifted.push_back(points.front());
    for (auto point : points) {
        point.seconds += delay;
        shifted.push_back(point);
    }
    if (held)
        shifted.back().seconds = horizon;
    return shifted;
}

inline std::optional<double>
independentFirst(const Points& first, const Points& second, double radius) {
    std::optional<double> earliest;
    for (std::size_t i = 1; i < first.size(); ++i)
        for (std::size_t j = 1; j < second.size(); ++j) {
            const auto hit = rgn::coordination_detail::firstConflict(
                first[i - 1], first[i], second[j - 1], second[j], radius);
            if (hit && (!earliest || *hit < *earliest))
                earliest = hit;
        }
    return earliest;
}

inline void compare(const Points& first,
                    const Points& second,
                    float scale,
                    double origin,
                    double delay,
                    bool held,
                    bool reverse) {
    auto* memory = std::pmr::new_delete_resource();
    const Index ai(first, memory, [] {}, 0), bi(second, memory, [] {}, 1);
    const Index::View av{&ai, delay, origin + 32., held}, bv{&bi, .375, origin + 32., held};
    const double radius = .4 * double(scale);
    const auto expected = independentFirst(materialize(first, delay, origin + 32., held),
                                           materialize(second, .375, origin + 32., held),
                                           radius);
    const auto actual = Index::conflict(reverse ? bv : av, reverse ? av : bv, radius, [] {});
    const auto full = Index::conflict(
        reverse ? bv : av,
        reverse ? av : bv,
        radius,
        [] {},
        rgn::coordination_detail::ChronologicalFirstReservationContact{},
        rgn::coordination_detail::ReservationFullContactRange{});
    if (full != actual)
        throw std::runtime_error("range policies changed exact earliest contact");
    if (expected.has_value() != actual.has_value()
        || (expected && std::abs(*expected - *actual) > 1e-9))
        throw std::runtime_error("nonuniform indexed range lost its earliest continuous contact");
    const auto witness = Index::witness(reverse ? bv : av, reverse ? av : bv, radius, [] {});
    if (witness.has_value() != expected.has_value() || (witness && *witness + 1e-9 < *expected))
        throw std::runtime_error("nonuniform witness lost contact or preceded the first contact");
}

inline std::size_t verifyCatalog(std::size_t count, float scale, double origin) {
    std::size_t cases{};
    for (unsigned seed = 0; seed < 24; ++seed) {
        std::uint32_t state = seed + 173;
        const auto first = forecast(count, state, scale, origin, true);
        const auto second = forecast(count, state, scale, origin, false);
        for (bool held : {false, true})
            for (double delay : {0., .25, 2.})
                for (bool reverse : {false, true}) {
                    compare(first, second, scale, origin, delay, held, reverse);
                    ++cases;
                }
    }
    return cases;
}

inline void verify() {
    std::size_t cases{};
    for (float scale : {.001F, 1.F, 10000.F})
        for (double origin : {0., 1024.})
            for (std::size_t count : {4U, 9U, 21U})
                cases += verifyCatalog(count, scale, origin);
    if (cases != 5184)
        throw std::runtime_error("nonuniform index matrix incomplete");
    std::cout << "nonuniform index cases=" << cases << '\n';
}
} // namespace cbs_test::nonuniform_index
