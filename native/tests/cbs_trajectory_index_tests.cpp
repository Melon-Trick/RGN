#include <rgn/motion/control/cbs/relative_conflicts/boolean_storage.h>
#include <rgn/motion/control/reservation/departure/options.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/continuous_reservation_collision.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/coordination/reservation_conflict_cache.h>
#include <rgn/planning/coordination/reservation_trajectory_index.h>

#include <array>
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

#include "cbs_contact_range_fixture.h"
#include "cbs_nonuniform_index_fixture.h"
#include "cbs_witness_limits_fixture.h"
#include "forecast_point_storage_fixture.h"

using namespace rgn;
using namespace rgn::coordination_detail;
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
        const auto witness = ReservationTrajectoryIndex::witness(
            reverse ? bv : av, reverse ? av : bv, radius, [] {});
        if (witness.has_value() != expected.has_value())
            throw std::runtime_error("positive probe changed continuous collision existence");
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
void delayedPrimitiveKnots() {
    using Index = ReservationTrajectoryIndex;
    const auto charge = [] {};
    for (double quantum : {1.5, static_cast<double>(.05F)})
        for (double delay : {0., .15})
            for (std::size_t axis = 0; axis < 3; ++axis)
                for (float direction : {-1.F, 1.F}) {
                    const auto position = [=](float value) {
                        Vec3 out{};
                        if (axis == 0)
                            out.x = direction * value;
                        else if (axis == 1)
                            out.y = direction * value;
                        else
                            out.z = direction * value;
                        return out;
                    };
                    const std::array raw{NavigationTimedPoint{position(0), 0},
                                         NavigationTimedPoint{position(1), quantum},
                                         NavigationTimedPoint{position(2), 2 * quantum},
                                         NavigationTimedPoint{position(2), 4 * quantum}};
                    const std::array compact{raw[0], raw[2], raw[3]};
                    std::pmr::monotonic_buffer_resource memory;
                    const Index first(raw, &memory, charge, 1), second(compact, &memory, charge, 2);
                    const std::array obstacle{NavigationTimedPoint{position(1), delay},
                                              NavigationTimedPoint{position(1), quantum + delay}};
                    const Index fixed(obstacle, &memory, charge, 3);
                    // Removing an exactly affine source knot before rounding each
                    // absolute time + delay does not preserve the delayed polyline.
                    // Keep this logical sample contract for future storage changes.
                    const bool original =
                        Index::conflict({&first, delay}, {&fixed}, 0x1p-60, charge).has_value();
                    const bool removed =
                        Index::conflict({&second, delay}, {&fixed}, 0x1p-60, charge).has_value();
                    if (!original || removed != (delay == 0))
                        throw std::runtime_error(
                            "delayed primitive knots changed contact identity");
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
void relativeConflicts() {
    using Option = motion_detail::ReservationDepartureOption;
    auto* memory = std::pmr::get_default_resource();
    std::size_t comparisons{};
    for (float scale : {.001F, 1.F, 10000.F}) {
        const Points a{{{-scale, 0, 0}, 0}, {{scale, 0, 0}, 1}, {{scale, 0, 0}, 2}};
        const Points b{{{0, -scale, 0}, 0}, {{0, scale, 0}, 1}, {{0, scale, 0}, 2}};
        const auto oracle = [&](std::size_t first, Option x, std::size_t, Option y) {
            return brute(shifted(first == 0 ? a : b, double(x.tick) / 64., true),
                         shifted(first == 0 ? b : a, double(y.tick) / 64., true),
                         double(scale) * .25);
        };
        for (std::size_t capacity : {0U, 1U, 4096U}) {
            ReservationRelativeConflictStorage<> cache(
                capacity, std::size_t{4} * 1024 * 1024, memory);
            for (std::size_t first : {0U, 1U, 2U, 63U, 64U, 65U, 127U, 128U})
                for (std::size_t second : {0U, 1U, 2U, 63U, 64U, 65U, 127U, 128U})
                    for (std::size_t common : {0U, 3U, 129U}) {
                        const Option x{0, first + common}, y{0, second + common};
                        const bool expected = oracle(0, x, 1, y).has_value();
                        if (cache.conflict(0, x, 1, y, oracle, [] {}) != expected
                            || cache.conflict(1, y, 0, x, oracle, [] {}) != expected)
                            throw std::runtime_error("relative cache disagrees with swept bodies");
                        comparisons += 2;
                    }
        }
    }
    std::size_t calls{}, charged{};
    ReservationRelativeConflictStorage<> cache(4096, std::size_t{4} * 1024 * 1024, memory);
    const auto predicate = [&](std::size_t a, Option x, std::size_t b, Option y) {
        ++calls;
        ++charged;
        return (a + b + x.route + y.route + x.tick + y.tick) % 3 == 0;
    };
    for (std::size_t common = 0; common < 32; ++common)
        for (std::size_t tick = 0; tick < 129; ++tick) {
            const bool expected = (1 + tick) % 3 == 0;
            if (cache.conflict(0, {0, common + tick}, 1, {0, common}, predicate, [&] { ++charged; })
                != expected)
                throw std::runtime_error("relative bit cache changed a retained result");
        }
    if (calls != 129 || charged != std::size_t{32} * 129)
        throw std::runtime_error("shared departure shifts repeat collision geometry");
    // A single slot forces every identity collision; routes and agent IDs must survive.
    ReservationRelativeConflictStorage<> eviction(1, std::size_t{4} * 1024 * 1024, memory);
    for (std::size_t a = 0; a < 8; ++a)
        for (std::size_t route = 0; route < 4; ++route)
            for (std::size_t tick = 0; tick < 130; ++tick) {
                const Option x{route, tick}, y{3 - route, 0};
                const bool expected = predicate(a, x, a + 1, y);
                if (eviction.conflict(a, x, a + 1, y, predicate, [] {}) != expected)
                    throw std::runtime_error("relative cache eviction changed route identity");
            }
    std::cout << "relative swept comparisons=" << comparisons
              << "; shared-shift oracle calls=129/4128\n";
}
void positiveWitness() {
    Points a, b;
    for (std::size_t i = 0; i <= 512; ++i) {
        const float coordinate = -16.F + static_cast<float>(i) * .0625F;
        const double time = static_cast<double>(i) * .0625;
        a.push_back({{coordinate, 0, 0}, time});
        b.push_back({{0, coordinate, 0}, time});
    }
    a.push_back({a.back().position, 33});
    b.push_back({b.back().position, 33});
    auto* memory = std::pmr::get_default_resource();
    const ReservationTrajectoryIndex first(a, memory, [] {}, 0), second(b, memory, [] {}, 1);
    std::size_t original{}, probed{};
    const auto earliest =
        ReservationTrajectoryIndex::conflict({&first}, {&second}, 1., [&] { ++original; });
    const auto witness =
        ReservationTrajectoryIndex::witness({&first}, {&second}, 1., [&] { ++probed; });
    if (!earliest || !witness || *earliest >= *witness || probed >= original)
        throw std::runtime_error("positive witness must save work without replacing first contact");
    std::cout << "positive witness work=" << original << " -> " << probed << '\n';
}
void jointProjectionRejection() {
    for (float scale : {.001F, 1.F, 10000.F}) {
        const Vec3 startA{.375F, .625F, .125F}, endA{-4.F, -3.25F, -2.F};
        const Vec3 startB{-1.875F, .625F, -1.5F}, endB{-1.625F, 1.375F, -3.75F};
        const auto curve = [scale](Vec3 first, Vec3 last) {
            Points points;
            for (std::size_t i = 0; i <= 32; ++i) {
                const float fraction = static_cast<float>(i) / 32.F;
                points.push_back({{std::lerp(first.x, last.x, fraction) * scale,
                                   std::lerp(first.y, last.y, fraction) * scale,
                                   std::lerp(first.z, last.z, fraction) * scale},
                                  static_cast<double>(i) / 32.});
            }
            points.push_back({points.back().position, 2});
            return points;
        };
        const auto a = curve(startA, endA), b = curve(startB, endB);
        const double radius = 1.375 * static_cast<double>(scale);
        if (brute(a, b, radius))
            throw std::runtime_error("joint projection fixture must remain physically clear");
        auto* memory = std::pmr::get_default_resource();
        const ReservationTrajectoryIndex first(a, memory, [] {}, 0), second(b, memory, [] {}, 1);
        for (bool reverse : {false, true}) {
            std::size_t work{};
            const ReservationTrajectoryIndex::View av{&first}, bv{&second};
            const auto hit = ReservationTrajectoryIndex::conflict(
                reverse ? bv : av, reverse ? av : bv, radius, [&] { ++work; });
            std::cout << "joint projection scale=" << scale << " reverse=" << reverse
                      << " work=" << work << '\n';
            if (hit || work != 1)
                throw std::runtime_error(
                    "joint projections must reject the root without leaf searches");
        }
        for (double delay : {0., .375, 1.5})
            for (bool held : {false, true})
                compare(a, b, radius, delay, held);
        // A rigid transform changes the projection groups; clearance still agrees
        // with the continuous oracle, regardless of which broad bound rejects it.
        auto transformedA = a, transformedB = b;
        const auto transform = [scale](Points& points) {
            for (auto& point : points) {
                const auto p = point.position;
                point.position = {-p.y + 17.F * scale, p.x - 9.F * scale, p.z + 5.F * scale};
            }
        };
        transform(transformedA);
        transform(transformedB);
        compare(transformedA, transformedB, radius, .375, true);
    }
}
void probeFallbacks() {
    const Points a{{{-2, 0, 0}, 0}, {{0, 0, 0}, 1}, {{2, 0, 0}, 2}, {{2, 0, 0}, 3}};
    const Points hidden{{{0, -2, 0}, 0}, {{0, 0, 0}, 1}, {{0, -2, 0}, 2}, {{0, -2, 0}, 3}};
    const Points detour{
        {{0, -2, 0}, 0}, {{5, -2, 0}, .5}, {{5, 2, 0}, 1.5}, {{0, 2, 0}, 2}, {{0, 2, 0}, 3}};
    auto* memory = std::pmr::get_default_resource();
    const ReservationTrajectoryIndex first(a, memory, [] {}, 0);
    for (const auto* points : {&hidden, &detour}) {
        const ReservationTrajectoryIndex second(*points, memory, [] {}, 1);
        const auto expected = brute(a, *points, .5);
        const auto actual = ReservationTrajectoryIndex::witness({&first}, {&second}, .5, [] {});
        if (actual.has_value() != expected.has_value() || actual.has_value() != (points == &hidden))
            throw std::runtime_error("a coarse chord cannot certify either contact or clearance");
    }
}
void radiusCacheIdentity() {
    using framework_detail::LinearRadiusSum;
    using Index = ReservationTrajectoryIndex;
    const float tiny = 0x1p-60F;
    const Points a{{{1, 0, 0}, 0}, {{1, 0, 0}, 1}},
        b{{{-2 * tiny, 0, 0}, 0}, {{-2 * tiny, 0, 0}, 1}};
    auto* memory = std::pmr::get_default_resource();
    const ReservationTrajectoryIndex first(a, memory, [] {}, 0), second(b, memory, [] {}, 1);
    const Index::View av{&first}, bv{&second};
    ReservationConflictCache cache(memory, 8, 65536);
    std::size_t work{};
    const auto charge = [&] { ++work; };
    if (cache.conflict(av, bv, LinearRadiusSum{1, tiny}, charge)
        || !cache.conflict(av, bv, LinearRadiusSum{1, 2 * tiny}, charge))
        throw std::runtime_error("cache aliased two unequal radius sums rounded to one");
    work = 0;
    if (!cache.conflict(av, bv, LinearRadiusSum{2 * tiny, 1}, charge) || work != 1)
        throw std::runtime_error("equivalent binary32 pair did not retain its cache identity");
    if (cache.conflict(av, bv, LinearRadiusSum{1}, charge))
        throw std::runtime_error("paired radius key aliased a scalar");
    for (unsigned value = 0; value < 192; ++value) {
        const float small = tiny * (.5F + static_cast<float>(value) / 64.F);
        if (cache.conflict(av, bv, LinearRadiusSum{1, small}, charge).has_value()
            != (small >= 2 * tiny))
            throw std::runtime_error("colliding cache slots changed primitive radius contacts");
    }
    const LinearRadiusSum wide{1, 0x1.0000000000001p-60};
    for (int repeat = 0; repeat < 2; ++repeat) {
        work = 0;
        if (cache.conflict(av, bv, wide, charge) || work <= 1)
            throw std::runtime_error("non-binary32 pair must use the complete uncached oracle");
    }
}
} // namespace
int main() {
    try {
        forecast_test::verify();
        cbs_test::contact_range::verify();
        cbs_test::nonuniform_index::verify();
        cbs_test::witness_limits::verify();
        variedTrajectories();
        boundaryContacts();
        delayedPrimitiveKnots();
        diagonalRejection();
        relativeConflicts();
        positiveWitness();
        jointProjectionRejection();
        probeFallbacks();
        radiusCacheIdentity();
        std::cout
            << "continuous oracle, shifts, held goals, scales and contact boundaries passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
