#include <rgn/motion/control/reservation_departure_options.h>
#include <rgn/motion/control/reservation_relative_conflicts.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/coordination/reservation_contact_band.h>
#include <rgn/planning/coordination/reservation_trajectory_index.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory_resource>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace rgn;
using namespace rgn::coordination_detail;
namespace {
using Points = std::vector<NavigationTimedPoint>;
using Option = motion_detail::ReservationDepartureOption;
using Index = ReservationTrajectoryIndex;
constexpr double quantum = 1. / 64.;
constexpr std::size_t maximum = 128;

std::pair<std::size_t, std::size_t> compare(
    const Points& a, const Points& b, double radius, std::size_t capacity, bool anticipate = true) {
    auto* memory = std::pmr::get_default_resource();
    const std::array indices{Index(a, memory, [] {}, 0), Index(b, memory, [] {}, 1)};
    ReservationRelativeConflicts cache(capacity, std::size_t{4} * 1024 * 1024, memory);
    const auto view = [&](std::size_t agent, Option option) {
        return Index::View{&indices[agent], static_cast<double>(option.tick) * quantum, 32, true};
    };
    std::size_t queries{}, oracleCalls{}, certified{};
    const auto oracle = [&](std::size_t x, Option p, std::size_t y, Option q) {
        ++oracleCalls;
        return Index::witness(view(x, p), view(y, q), radius, [] {});
    };
    const auto enrich = [&](std::size_t x,
                            Option p,
                            std::size_t y,
                            Option q,
                            const auto& hit,
                            std::uint64_t known,
                            std::uint64_t hits) {
        if (!anticipate)
            return std::uint64_t{};
        const auto moving = q.tick ? view(y, q) : view(x, p);
        const auto fixed = q.tick ? view(x, p) : view(y, q);
        const auto mask = ReservationContactBand::certify(moving,
                                                          fixed,
                                                          radius,
                                                          *hit,
                                                          quantum,
                                                          std::max(p.tick, q.tick),
                                                          maximum,
                                                          known,
                                                          hits,
                                                          [] {});
        certified += static_cast<std::size_t>(std::popcount(mask));
        return mask;
    };
    for (const std::size_t common : {0U, 137U})
        for (bool negative : {false, true})
            for (std::size_t i = 0; i <= maximum; ++i) {
                // Permutation visits block boundaries and avoids assuming sorted requests.
                const auto tick = (i * 67) % (maximum + 1);
                const Option p{0, common + (negative ? 0 : tick)};
                const Option q{0, common + (negative ? tick : 0)};
                const bool expected =
                    Index::conflict(view(0, p), view(1, q), radius, [] {}).has_value();
                for (bool swapped : {false, true}) {
                    const bool actual = swapped ? cache.conflict(
                                                      1, q, 0, p, oracle, [] {}, enrich)
                                                : cache.conflict(0, p, 1, q, oracle, [] {}, enrich);
                    if (actual != expected)
                        throw std::runtime_error(
                            "contact band changed continuous collision existence");
                    ++queries;
                }
            }
    std::cout << "queries=" << queries << " oracle=" << oracleCalls << " certified=" << certified
              << '\n';
    return {oracleCalls, certified};
}
void varied() {
    std::uint32_t seed = 199;
    const auto sample = [&] {
        seed = seed * 1664525U + 1013904223U;
        return static_cast<float>((seed >> 16U) % 65U) * .125F - 4.F;
    };
    for (float scale : {.001F, 1.F, 10000.F})
        for (std::size_t trial = 0; trial < 24; ++trial) {
            Points a{{{-8 * scale, 0, 0}, 0}}, b{{{8 * scale, 0, 0}, 0}};
            for (std::size_t i = 1; i < 12; ++i) {
                const auto point = [&] {
                    return Vec3{sample() * scale, sample() * scale, sample() * scale};
                };
                a.push_back({point(), static_cast<double>(i) * .125});
                b.push_back({point(), static_cast<double>(i) * .125});
            }
            a.back().position = a[a.size() - 2].position;
            b.back().position = b[b.size() - 2].position;
            compare(a, b, .75 * static_cast<double>(scale), trial % 2 ? 1 : 4096);
            compare(a, b, .75 * static_cast<double>(scale), trial % 2 ? 1 : 4096, false);
        }
}
void reduction() {
    Points a, b;
    for (std::size_t i = 0; i <= 512; ++i) {
        const auto value = -4.F + static_cast<float>(i) / 64.F;
        const auto time = static_cast<double>(i) / 64.;
        a.push_back({{value, 0, 0}, time});
        b.push_back({{0, value, 0}, time});
    }
    a.push_back({a.back().position, 9});
    b.push_back({b.back().position, 9});
    const auto [calls, certified] = compare(a, b, 1., 4096);
    if (certified < 32 || calls >= 200)
        throw std::runtime_error(
            "adjacent certified departures repeated complete trajectory searches");
    compare(a, b, 1., 0);
    const auto [ordinaryCalls, empty] = compare(a, b, 1., 4096, false);
    if (empty || ordinaryCalls <= calls)
        throw std::runtime_error("optional empty enrichment must retain the full exact oracle");
}
} // namespace
int main() {
    try {
        varied();
        reduction();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
