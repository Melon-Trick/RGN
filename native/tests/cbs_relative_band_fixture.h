#pragma once
#include <rgn/framework/hashing/hash_mix.h>
#include <rgn/motion/control/cbs/band_certification.h>
#include <rgn/motion/control/reservation_delay_bands.h>
#include <rgn/motion/control/reservation_relative_band_contract.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/reservation_trajectory_index.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "cbs_difference_bounds_fixture.h"
namespace cbs_test::relative_band {
using namespace rgn;
using namespace rgn::coordination_detail;
using Points = std::vector<NavigationTimedPoint>;
using Band = ReservationRelativeDelayBand;
using Bound = ReservationDifferenceBound;
using Index = ReservationTrajectoryIndex;
inline constexpr std::size_t maximum = 48;
inline constexpr Bound cap = 48;
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct ForwardCertification {
    template <class Conflict, class Expand>
    auto operator()(std::span<const Band> cache,
                    ReservationRelativeBandQuery query,
                    Bound limit,
                    const Conflict& conflict,
                    const Expand& expand) const {
        return CbsDefaultRelativeBandCertification{}(cache, query, limit, conflict, expand);
    }
};
template <class Policy>
class ConfiguredBands {
    ReservationDelayBands bands_;

public:
    ConfiguredBands(std::size_t count, std::size_t limit, std::pmr::memory_resource* memory)
        : bands_(count, limit, memory) {}
    template <class Conflict, class Expand>
    auto certify(std::size_t a,
                 std::size_t b,
                 Bound relative,
                 const Conflict& conflict,
                 const Expand& expand,
                 std::size_t firstRoute = 0,
                 std::size_t secondRoute = 0) {
        return bands_.certify(a, b, relative, conflict, expand, firstRoute, secondRoute, Policy{});
    }
};
struct Shape {
    Points first, second;
    double quantum{}, radius{}, horizon{};
};
inline Shape shape(float scale, unsigned transform, double offset, double quantum) {
    const auto point = [&](float x, float y) {
        const std::array<float, 3> axes{x * scale, y * scale, 0};
        return Vec3{axes[transform % 3] + 3 * scale,
                    axes[(transform + 1) % 3] - 7 * scale,
                    axes[(transform + 2) % 3] + 11 * scale};
    };
    Shape result;
    result.first = {{point(-4, 0), offset}, {point(4, 0), offset + 8}, {point(4, 0), offset + 9}};
    result.second = {{point(0, 8), offset},
                     {point(0, 8), offset + 2},
                     {point(0, 0), offset + 3},
                     {point(0, 0), offset + 5},
                     {point(0, 8), offset + 6},
                     {point(0, 8), offset + 10},
                     {point(0, 0), offset + 11},
                     {point(0, 0), offset + 13},
                     {point(0, 8), offset + 14},
                     {point(0, 8), offset + 15}};
    result.quantum = quantum;
    result.radius = .25 * static_cast<double>(scale);
    result.horizon = offset + 128;
    return result;
}
struct Trace {
    std::size_t paid{}, oracleCalls{}, fingerprint{};
    void record(std::size_t value) {
        fingerprint = foundation_detail::combineHash(fingerprint, value);
    }
    void charge() {
        ++paid;
        record(31);
    }
    void oracle(Bound relative) {
        ++oracleCalls;
        record(static_cast<std::size_t>(relative));
    }
};
template <class Expand>
bool contact(const std::array<Index, 2>& indices,
             const Shape& world,
             std::size_t a,
             std::size_t b,
             Bound relative,
             const Expand& expand,
             std::size_t common = 0) {
    const Index::View first{
        &indices[a],
        static_cast<double>(common + static_cast<std::size_t>(std::max<Bound>(0, relative)))
            * world.quantum,
        world.horizon,
        true};
    const Index::View second{
        &indices[b],
        static_cast<double>(common + static_cast<std::size_t>(std::max<Bound>(0, -relative)))
            * world.quantum,
        world.horizon,
        true};
    return Index::conflict(first, second, world.radius, expand).has_value();
}
inline std::pair<Bound, Bound> component(const std::array<bool, 2 * maximum + 1>& mask,
                                         Bound relative) {
    auto lower = relative, upper = relative;
    while (lower > -cap && mask[static_cast<std::size_t>(lower - 1 + cap)])
        --lower;
    while (upper < cap && mask[static_cast<std::size_t>(upper + 1 + cap)])
        ++upper;
    return {lower, upper};
}
inline void verifyBand(const std::optional<Band>& result,
                       const std::array<bool, 2 * maximum + 1>& mask,
                       Bound relative,
                       std::size_t a,
                       std::size_t b) {
    const bool expected = mask[static_cast<std::size_t>(relative + cap)];
    require(result.has_value() == expected,
            "clear departure must not acquire an unsafe certificate");
    if (!expected)
        return;
    const auto [lower, upper] = component(mask, relative);
    require(result->lower == lower && result->upper == upper && result->first == a
                && result->second == b && result->firstRoute == 0 && result->secondRoute == 0,
            "certificate must contain exactly one maximal keyed unsafe component");
}
struct Campaign {
    std::size_t scenes{}, queries{}, prefixes{}, identityChecks{}, fingerprint{};
    bool operator==(const Campaign&) const = default;
};
template <class Store>
void physical(Campaign& stats, const Shape& world, bool swapped, unsigned order) {
    difference_bounds::BoundedMemory memory(std::size_t{1024} * 1024);
    {
        const std::array indices{
            Index(world.first, &memory, [] {}, 0), Index(world.second, &memory, [] {}, 1)};
        const std::size_t a = swapped ? 1 : 0, b = swapped ? 0 : 1;
        std::array<bool, 2 * maximum + 1> mask{};
        for (Bound d = -cap; d <= cap; ++d) {
            mask[static_cast<std::size_t>(d + cap)] = contact(indices, world, a, b, d, [] {});
            require(mask[static_cast<std::size_t>(d + cap)]
                        == contact(
                            indices, world, a, b, d, [] {}, 7),
                    "certified dyadic common departure shift must preserve full contact existence");
        }
        Store cache(2, maximum, &memory);
        Trace trace;
        const auto expand = [&] { trace.charge(); };
        const auto oracle = [&](std::size_t first, std::size_t second, Bound relative) {
            trace.oracle(relative);
            return contact(indices, world, first, second, relative, expand);
        };
        for (std::size_t i = 0; i < mask.size(); ++i) {
            const auto slot =
                order == 0 ? i : (order == 1 ? mask.size() - 1 - i : (i * 5) % mask.size());
            const auto d = static_cast<Bound>(slot) - cap;
            verifyBand(cache.certify(a, b, d, oracle, expand), mask, d, a, b);
            ++stats.queries;
        }
        stats.fingerprint = foundation_detail::combineHash(stats.fingerprint, trace.fingerprint);
        ++stats.scenes;
    }
    require(memory.liveBytes() == 0, "physical index and cached band PMR leases must be released");
}
template <class Store, class Warm>
void controlPrefix(Campaign& stats,
                   const Shape& world,
                   const std::array<Index, 2>& indices,
                   const std::optional<Band>& expected,
                   std::size_t total,
                   PathStatus status,
                   std::size_t limit,
                   const Warm& warm) {
    difference_bounds::BoundedMemory memory(std::size_t{1024} * 1024);
    {
        Store cache(2, maximum, &memory);
        require(warm(cache).has_value(), "first component warm before prefix");
        std::size_t paid{};
        bool refused = false;
        const auto expand = [&] {
            if (paid == limit)
                throw query_detail::QueryFailure(status);
            ++paid;
        };
        const auto oracle = [&](std::size_t a, std::size_t b, Bound d) {
            return contact(indices, world, a, b, d, expand);
        };
        try {
            const auto result = cache.certify(0, 1, 16, oracle, expand);
            require(limit == total && result && result->lower == expected->lower
                        && result->upper == expected->upper,
                    "completed prefix preserves full certificate");
        } catch (const query_detail::QueryFailure& e) {
            require(e.status == status && paid == limit && limit < total,
                    "refused prefix preserves admitted work and status");
            refused = true;
        }
        require(refused == (limit < total), "all incomplete control prefixes refuse");
        std::size_t calls{};
        const auto retry = cache.certify(
            0,
            1,
            16,
            [&](std::size_t a, std::size_t b, Bound d) {
                ++calls;
                return contact(indices, world, a, b, d, [] {});
            },
            [] {});
        require(retry && retry->lower == expected->lower && retry->upper == expected->upper
                    && (calls > 0) == refused,
                "refusal must not publish a partial cached component");
        calls = 0;
        cache.certify(
            0,
            1,
            0,
            [&](auto, auto, auto) {
                ++calls;
                return false;
            },
            [] {});
        require(calls == 0, "earlier cached component survives later control refusal");
    }
    require(memory.liveBytes() == 0, "refused cache PMR leases must be released");
    ++stats.prefixes;
}
template <class Store>
void disconnected(Campaign& stats) {
    const auto world = shape(1, 0, 0, .5);
    const std::array indices{Index(
                                 world.first, std::pmr::get_default_resource(), [] {}, 0),
                             Index(world.second, std::pmr::get_default_resource(), [] {}, 1)};
    require(contact(indices, world, 0, 1, 0, [] {}) && !contact(indices, world, 0, 1, 8, [] {})
                && contact(indices, world, 0, 1, 16, [] {}),
            "real segment pairs have disconnected relative collision components");
    Trace reference;
    Store complete(2, maximum, std::pmr::get_default_resource());
    const auto warm = [&](Store& cache) {
        return cache.certify(
            0,
            1,
            0,
            [&](std::size_t a, std::size_t b, Bound d) {
                return contact(indices, world, a, b, d, [] {});
            },
            [] {});
    };
    require(warm(complete).has_value(), "first component warmed");
    const auto fullExpand = [&] { reference.charge(); };
    const auto fullOracle = [&](std::size_t a, std::size_t b, Bound d) {
        reference.oracle(d);
        return contact(indices, world, a, b, d, fullExpand);
    };
    const auto expected = complete.certify(0, 1, 16, fullOracle, fullExpand);
    require(expected && expected->lower > 8, "second certificate must not bridge a safe departure");
    for (auto status : {PathStatus::budgetExceeded, PathStatus::cancelled})
        for (std::size_t limit = 0; limit <= reference.paid; ++limit) {
            controlPrefix<Store>(
                stats, world, indices, expected, reference.paid, status, limit, warm);
        }
}
template <class Store>
void identities(Campaign& stats) {
    Store cache(2, maximum, std::pmr::get_default_resource());
    std::size_t calls{};
    const auto hit = [&](auto, auto, Bound d) {
        ++calls;
        return d >= -2 && d <= 3;
    };
    require(cache.certify(0, 1, 0, hit, [] {}).has_value(), "identity cache warm");
    calls = 0;
    require(cache.certify(0, 1, 2, hit, [] {}).has_value() && calls == 0,
            "same keyed component is cached");
    for (const auto route : {std::size_t{1}, std::numeric_limits<std::size_t>::max()}) {
        const auto clear = [&](auto, auto, auto) {
            ++calls;
            return false;
        };
        require(!cache.certify(
                    0, 1, 0, clear, [] {}, route, 0)
                    && calls == 1,
                "first route identity must not alias cached component");
        calls = 0;
        require(!cache.certify(
                    0, 1, 0, clear, [] {}, 0, route)
                    && calls == 1,
                "second route identity must not alias cached component");
        calls = 0;
        stats.identityChecks += 2;
    }
    const auto reversed = cache.certify(
        1,
        0,
        0,
        [&](auto, auto, auto) {
            ++calls;
            return false;
        },
        [] {});
    require(!reversed && calls == 1, "ordered agent identities do not reuse an untransformed band");
    ++stats.identityChecks;
}
template <class Store>
void requestOrders(Campaign& stats, const Shape& world) {
    for (bool swapped : {false, true})
        for (unsigned order : {0U, 1U, 2U})
            physical<Store>(stats, world, swapped, order);
}
template <class Store>
void timeVariants(Campaign& stats, float scale, unsigned transform) {
    for (const double offset : {0., 64.})
        for (const double quantum : {.25, .5})
            requestOrders<Store>(stats, shape(scale, transform, offset, quantum));
}
template <class Store>
Campaign suite() {
    Campaign stats;
    for (const float scale : {.001f, 1.f, 10000.f})
        for (unsigned transform : {0U, 1U, 2U})
            timeVariants<Store>(stats, scale, transform);
    disconnected<Store>(stats);
    identities<Store>(stats);
    require(stats.scenes == 216 && stats.queries == 20952 && stats.identityChecks == 5,
            "relative-band campaign must remain complete");
    std::cout << "relative_band_scenes=" << stats.scenes << " band_requests=" << stats.queries
              << " paid_prefixes=" << stats.prefixes << " identities=" << stats.identityChecks
              << " trace=" << stats.fingerprint << '\n';
    return stats;
}
inline void verify() {
    const auto concrete = suite<ReservationDelayBands>();
    const auto substituted = suite<ConfiguredBands<ForwardCertification>>();
    require(concrete == substituted,
            "substituted band certification preserves physical results and exact paid trace");
}
} // namespace cbs_test::relative_band
