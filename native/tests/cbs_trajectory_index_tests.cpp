#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/continuous_reservation_collision.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/coordination/reservation_trajectory_index.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <optional>
#include <stdexcept>
#include <vector>

using namespace beyond_the_stars;
using namespace beyond_the_stars::coordination_detail;
namespace {
using Points = std::vector<NavigationTimedPoint>;
Points shifted(const Points& source, double delay, bool held) {
    Points result;
    if (delay > 0)
        result.push_back(source.front());
    for (const auto& point : source)
        result.push_back({point.position, point.seconds + delay});
    if (held)
        result.back().seconds = 32;
    return result;
}
std::optional<double> brute(const Points& a, const Points& b, double radius) {
    std::optional<double> result;
    for (std::size_t i = 1; i < a.size(); ++i)
        for (std::size_t j = 1; j < b.size(); ++j) {
            const auto hit = firstConflict(a[i - 1], a[i], b[j - 1], b[j], radius);
            if (hit && (!result || *hit < *result))
                result = hit;
        }
    return result;
}
void compare(const Points& a, const Points& b, double radius, double delay, bool held) {
    auto* memory = std::pmr::get_default_resource();
    const ReservationTrajectoryIndex first(a, memory, [] {}, 0), second(b, memory, [] {}, 1);
    const ReservationTrajectoryIndex::View av{&first, delay, 32, held}, bv{&second, .375, 32, held};
    const auto expected = brute(shifted(a, delay, held), shifted(b, .375, held), radius);
    for (bool reverse : {false, true}) {
        const auto actual = ReservationTrajectoryIndex::conflict(
            reverse ? bv : av, reverse ? av : bv, radius, [] {});
        if (actual.has_value() != expected.has_value()
            || (actual && std::abs(*actual - *expected) > 1e-9))
            throw std::runtime_error(
                "spatial index changed a continuous collision or contact time");
    }
}
void variedTrajectories() {
    std::uint32_t state = 921;
    const auto sample = [&] {
        state = state * 1664525U + 1013904223U;
        return static_cast<float>((state >> 16U) % 65U) * .125F - 4.F;
    };
    for (float scale : {.001F, 1.F, 10000.F})
        for (std::size_t trial = 0; trial < 96; ++trial) {
            Points a, b;
            for (std::size_t i = 0; i < 12; ++i) {
                const auto point = [&] {
                    return Vec3{(sample() - 12.F) * scale,
                                (sample() + 7.F) * scale,
                                (sample() + 2.F) * scale};
                };
                a.push_back({point(), static_cast<double>(i) * .125});
                b.push_back({point(), static_cast<double>(i) * .125});
            }
            a.back().position = a[a.size() - 2].position;
            b.back().position = b[b.size() - 2].position;
            for (bool held : {false, true})
                for (double delay : {0., .375, 1.5})
                    compare(a, b, .6 * static_cast<double>(scale), delay, held);
        }
}
void boundaryContacts() {
    for (float scale : {.00001F, 1.F, 100000.F})
        for (float offset : {std::nextafter(scale, 0.F),
                             scale,
                             std::nextafter(scale, std::numeric_limits<float>::infinity())}) {
            const Points a{{{0, 0, 0}, 0}, {{scale, 0, 0}, 1}, {{scale, 0, 0}, 2}};
            const Points b{{{0, offset, 0}, 0}, {{scale, offset, 0}, 1}, {{scale, offset, 0}, 2}};
            compare(a, b, static_cast<double>(scale), 0, true);
        }
}
void diagonalRejection() {
    Points a, b;
    for (std::size_t i = 0; i <= 512; ++i) {
        const float value = static_cast<float>(i) * .125F;
        const double time = static_cast<double>(i) * .125;
        a.push_back({{value, value, 0}, time});
        b.push_back({{value - .8F, value + .8F, 0}, time});
    }
    auto* memory = std::pmr::get_default_resource();
    const ReservationTrajectoryIndex first(a, memory, [] {}, 0), second(b, memory, [] {}, 1);
    std::size_t work{};
    const auto hit = ReservationTrajectoryIndex::conflict({&first}, {&second}, 1., [&] { ++work; });
    if (hit || brute(a, b, 1.))
        throw std::runtime_error("separated diagonal trajectories must remain collision free");
    std::cout << "diagonal broad-phase work=" << work << '\n';
    if (work > 4)
        throw std::runtime_error("separated diagonal trajectories descend into the segment tree");
}
} // namespace
int main() {
    try {
        variedTrajectories();
        boundaryContacts();
        diagonalRejection();
        std::cout
            << "continuous oracle, shifts, held goals, scales and contact boundaries passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
