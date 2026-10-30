#pragma once

#include <rgn/motion/control/reservation/departure/default_search.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

#include "cbs_departure_fixture.h"

namespace cbs_test::departure_search {
using namespace rgn;
using namespace rgn::motion_detail;

struct ZeroTickSeed {
    std::optional<std::size_t> operator()(double, double, double, std::size_t) const noexcept {
        return 0;
    }
};
struct WrongSeed {
    std::size_t operator()(double, double, double, std::size_t) const {
        return 0;
    }
};
static_assert(ReservationDepartureTickSeed<ZeroTickSeed>);
static_assert(!ReservationDepartureTickSeed<WrongSeed>);

inline void numericSeeds() {
    using Optional = std::optional<std::size_t>;
    struct Case {
        double threshold, base, quantum;
        std::size_t cap;
        Optional expected;
    };
    constexpr auto limit = std::numeric_limits<std::size_t>::max();
    const auto infinity = std::numeric_limits<double>::infinity();
    const std::array cases{Case{0, 0, 1, 0, 0},
                           Case{1, 0, 1, 7, 0},
                           Case{2, 0, 1, 7, 1},
                           Case{std::nextafter(2., 0.), 0, 1, 7, 0},
                           Case{std::nextafter(2., infinity), 0, 1, 7, 1},
                           Case{3.25, 0, 1, 7, 2},
                           Case{8, 0, 1, 7, 7},
                           Case{9, 0, 1, 7, std::nullopt},
                           Case{1.e10 + .375, 1.e10, .125, 7, 2},
                           Case{static_cast<double>(limit), 0, 1, limit, 0},
                           Case{1.e300, -1.e300, .125, limit, 0},
                           Case{infinity, 0, 1, 0, 0},
                           Case{-infinity, 0, 1, 7, 0},
                           Case{std::numeric_limits<double>::quiet_NaN(), 0, 1, 7, 0},
                           Case{1, 0, std::numeric_limits<double>::denorm_min(), 7, 0}};
    const ReservationConservativeDepartureTickSeed seed;
    for (const auto& c : cases)
        if (seed(c.threshold, c.base, c.quantum, c.cap) != c.expected)
            throw std::runtime_error("conservative seed lost a numeric boundary");
}

inline void substitutableEnumeration() {
    std::array<NavigationPreparedReservation, 3> routes;
    const std::array<NavigationPreparedReservationCatalog, 1> catalogs{{{routes}}};
    const ReservationCandidateView agents(catalogs);
    const std::array<std::optional<DepartureOption>, 4> exclusions{
        std::nullopt, DepartureOption{0, 0}, DepartureOption{1, 1}, DepartureOption{2, 3}};
    const std::array<std::optional<std::size_t>, 6> selected{
        std::nullopt,
        std::size_t{0},
        std::size_t{1},
        std::size_t{2},
        routes.size(),
        std::numeric_limits<std::size_t>::max()};
    const ReservationCanonicalRouteDeparture lazy;
    const ReservationLazyRouteDeparture<ZeroTickSeed> full;
    std::size_t cases{};
    for (const double quantum : {.001, .125, 1000.})
        for (const double clock : {0., 1.e10})
            for (unsigned bodies = 0; bodies < 3; ++bodies) {
                for (std::size_t route = 0; route < routes.size(); ++route) {
                    auto& candidate = routes[route];
                    candidate.canWait = route != bodies;
                    candidate.observed.velocity =
                        route == (bodies + 1) % 3 ? Vec3{1, 0, 0} : Vec3{};
                    const auto arrival = clock + (route == 2 ? .5 : 1.) * quantum;
                    candidate.schedule.points = {{{}, clock}, {{}, arrival}, {{}, arrival + 10}};
                }
                for (const std::size_t maximum : {0U, 1U, 3U, 7U})
                    for (const bool delay : {false, true})
                        for (const bool brake : {false, true}) {
                            const auto recovery =
                                NavigationReservationRecoverySettings{}.delay(delay).brake(brake);
                            for (unsigned pattern = 0; pattern < 4; ++pattern) {
                                const auto accept = [&](DepartureOption option) {
                                    return pattern == 0
                                           || (pattern < 3
                                               && (option.route + option.tick) % 3 == pattern - 1);
                                };
                                const auto exhaustiveAccept =
                                    [&](std::size_t,
                                        DepartureOption option,
                                        std::span<const coordination_detail::CbsFixedOccupancy>) {
                                        return accept(option);
                                    };
                                const ExhaustiveDeparture exhaustive{
                                    agents, recovery, maximum, quantum, exhaustiveAccept};
                                const auto expand = [] {};
                                static_assert(ReservationRouteDepartureSearch<decltype(lazy),
                                                                              decltype(accept),
                                                                              decltype(expand)>);
                                static_assert(ReservationRouteDepartureSearch<decltype(full),
                                                                              decltype(accept),
                                                                              decltype(expand)>);
                                for (const auto after : exclusions)
                                    for (const auto route : selected) {
                                        const auto expected =
                                            exhaustive(0, after, {}, std::nullopt, route);
                                        const auto actual = earliestReservationDeparture(routes,
                                                                                         after,
                                                                                         recovery,
                                                                                         maximum,
                                                                                         quantum,
                                                                                         accept,
                                                                                         expand,
                                                                                         route,
                                                                                         lazy);
                                        const auto unseeded = earliestReservationDeparture(routes,
                                                                                           after,
                                                                                           recovery,
                                                                                           maximum,
                                                                                           quantum,
                                                                                           accept,
                                                                                           expand,
                                                                                           route,
                                                                                           full);
                                        if (actual != expected || unseeded != expected)
                                            throw std::runtime_error("substituted departure seed "
                                                                     "lost canonical optimum");
                                        ++cases;
                                    }
                            }
                        }
            }
    if (cases != 27648)
        throw std::runtime_error("departure search matrix lost an axis");
    std::cout << "departure_search_cases=" << cases << '\n';
}

inline void coarseClockOptima() {
    std::array<NavigationPreparedReservation, 2> routes;
    const std::array<NavigationPreparedReservationCatalog, 1> catalogs{{{routes}}};
    const ReservationCandidateView agents(catalogs);
    const auto recovery = NavigationReservationRecoverySettings{}.delay().brake(false);
    std::size_t cases{};
    for (const double clock : {0., 1.e10, -1.e16, 1.e16, -1.e20, 1.e20, -1.e100, 1.e100})
        for (const double quantum : {.125, 1., 128.}) {
            const auto spacing =
                std::nextafter(std::abs(clock), std::numeric_limits<double>::infinity())
                - std::abs(clock);
            const auto extent = std::max(quantum, spacing * 2);
            for (auto& route : routes) {
                route.canWait = true;
                route.schedule.points = {{{}, clock - extent}, {{}, clock}, {{}, clock + extent}};
            }
            for (const std::size_t maximum : {7U, 8192U})
                for (std::size_t excluded = 0; excluded < routes.size(); ++excluded)
                    for (std::size_t selected = 0; selected < routes.size(); ++selected)
                        for (const std::size_t tick : {0U, 1U, 7U, 4096U, 8192U})
                            for (const bool holes : {false, true}) {
                                const auto accept =
                                    [&](std::size_t,
                                        DepartureOption option,
                                        std::span<const coordination_detail::CbsFixedOccupancy>) {
                                        return !holes || option.tick % 3 == 1;
                                    };
                                const ExhaustiveDeparture exhaustive{
                                    agents, recovery, maximum, quantum, accept};
                                const auto after = DepartureOption{excluded, tick};
                                const auto expected =
                                    exhaustive(0, after, {}, std::nullopt, selected);
                                const auto actual = earliestReservationDeparture(
                                    routes,
                                    after,
                                    recovery,
                                    maximum,
                                    quantum,
                                    [&](auto option) { return accept(0, option, {}); },
                                    [] {},
                                    selected);
                                if (actual != expected)
                                    throw std::runtime_error(
                                        "coarse clock discarded an equal-arrival canonical tick");
                                ++cases;
                            }
        }
    if (cases != 1920)
        throw std::runtime_error("coarse departure clock matrix lost an axis");
    std::cout << "coarse_clock_optima=" << cases << '\n';
}

inline void seedCoverage() {
    const ReservationConservativeDepartureTickSeed seed;
    std::size_t cases{};
    for (const int exponent : {-1000, -500, -40, 0, 40, 500, 1000})
        for (const double sign : {-1., 1.}) {
            const auto magnitude = std::ldexp(1., exponent);
            const auto spacing =
                std::nextafter(magnitude, std::numeric_limits<double>::infinity()) - magnitude;
            const auto base = sign * magnitude;
            for (const double ratio : {.25, 1., 8., 32., 128., 10000.})
                for (const std::size_t cap : {3U, 17U, 64U})
                    for (const auto after : {std::size_t{0}, std::size_t{1}, cap / 2, cap, cap + 1})
                        for (const double offset : {-spacing, 0., spacing}) {
                            const auto quantum = spacing * ratio;
                            const auto threshold =
                                base + offset + static_cast<double>(after) * quantum;
                            std::optional<std::size_t> earliest;
                            for (std::size_t tick = 0; tick <= cap; ++tick)
                                if (base + static_cast<double>(tick) * quantum >= threshold) {
                                    earliest = tick;
                                    break;
                                }
                            const auto first = seed(threshold, base, quantum, cap);
                            if ((earliest && (!first || *first > *earliest))
                                || (first && *first > cap))
                                throw std::runtime_error(
                                    "departure seed excluded a representable arrival tie");
                            ++cases;
                        }
        }
    if (cases != 3780)
        throw std::runtime_error("seed coverage matrix lost an exponent axis");
    std::cout << "seed_coverage_domains=" << cases << '\n';
}

inline void coarseClockRefusals() {
    std::array<NavigationPreparedReservation, 2> routes;
    for (auto& route : routes) {
        route.canWait = true;
        route.schedule.points = {{{}, 1.e16 - 4}, {{}, 1.e16}, {{}, 1.e16 + 4}};
    }
    const auto recovery = NavigationReservationRecoverySettings{}.delay().brake(false);
    for (const std::size_t cap : {1U, 3U, 7U})
        for (const auto status : {PathStatus::cancelled, PathStatus::budgetExceeded}) {
            std::size_t work{}, acceptance{};
            const auto expand = [&] {
                if (++work == cap)
                    throw query_detail::QueryFailure(status);
            };
            const auto accept = [&](DepartureOption) {
                ++acceptance;
                return true;
            };
            bool refused{};
            try {
                static_cast<void>(earliestReservationDeparture(
                    routes, DepartureOption{0, 8192}, recovery, 8192, .125, accept, expand, 1));
            } catch (const query_detail::QueryFailure& e) {
                refused = e.status == status;
            }
            if (!refused || work != cap || acceptance != 0)
                throw std::runtime_error("coarse clock fallback hid work or swallowed refusal");
        }
}

inline void chargedPrefixes() {
    std::array<NavigationPreparedReservation, 3> routes;
    for (std::size_t route = 0; route < routes.size(); ++route) {
        routes[route].canWait = true;
        routes[route].schedule.points = {{{}, 0}, {{}, route == 2 ? .5 : 1.}, {{}, 10}};
    }
    const auto recovery = NavigationReservationRecoverySettings{}.delay().brake(false);
    const std::array<DepartureOption, 3> accepted{{{0, 2}, {1, 1}, {2, 3}}};
    const std::array<std::size_t, 3> acceptanceWork{3, 5, 8};
    for (std::size_t stop = 0; stop <= 8; ++stop) {
        std::size_t work{};
        std::vector<DepartureOption> tested;
        const auto expand = [&] {
            if (++work == stop)
                throw query_detail::QueryFailure(PathStatus::cancelled);
        };
        const auto accept = [&](DepartureOption option) {
            tested.push_back(option);
            return option.tick >= 2;
        };
        bool cancelled{};
        std::optional<DepartureOption> result;
        try {
            result = earliestReservationDeparture(
                routes, DepartureOption{0, 1}, recovery, 7, .25, accept, expand);
        } catch (const query_detail::QueryFailure& e) {
            cancelled = e.status == PathStatus::cancelled;
        }
        const auto expectedCalls =
            stop == 0 ? accepted.size()
                      : static_cast<std::size_t>(std::count_if(
                            acceptanceWork.begin(), acceptanceWork.end(), [&](auto charge) {
                                return charge < stop;
                            }));
        if (cancelled != (stop != 0) || work != (stop == 0 ? 8 : stop)
            || tested.size() != expectedCalls
            || !std::equal(tested.begin(), tested.end(), accepted.begin())
            || (stop == 0 && result != DepartureOption{2, 3}))
            throw std::runtime_error("departure changed paid cancellation prefix");
    }
    for (std::size_t stop = 1; stop <= accepted.size(); ++stop) {
        std::size_t work{}, calls{};
        const auto expand = [&] { ++work; };
        const auto accept = [&](DepartureOption option) {
            if (++calls == stop)
                throw query_detail::QueryFailure(PathStatus::budgetExceeded);
            return option.tick >= 2;
        };
        bool refused{};
        try {
            static_cast<void>(earliestReservationDeparture(
                routes, DepartureOption{0, 1}, recovery, 7, .25, accept, expand));
        } catch (const query_detail::QueryFailure& e) {
            refused = e.status == PathStatus::budgetExceeded;
        }
        if (!refused || calls != stop || work != acceptanceWork[stop - 1])
            throw std::runtime_error("departure swallowed or reordered acceptance refusal");
    }
}

inline void selectedRouteBounds() {
    std::size_t cases{};
    for (const std::size_t count : {0U, 1U, 3U, 16U}) {
        std::vector<NavigationPreparedReservation> raw(count);
        std::vector<ReservationPreparedReadView> adapted;
        adapted.reserve(raw.size());
        for (const auto& route : raw)
            adapted.emplace_back(route);
        const std::array<std::optional<std::size_t>, 5> selections{
            std::nullopt,
            0,
            count == 0 ? 0 : count - 1,
            count,
            std::numeric_limits<std::size_t>::max()};
        for (const auto selected : selections)
            for (const auto routes :
                 {ReservationRouteReadView(raw), ReservationRouteReadView(adapted)}) {
                std::size_t calls{}, work{};
                const auto result = earliestReservationDeparture(
                    routes,
                    std::nullopt,
                    NavigationReservationRecoverySettings{}.delay(false),
                    0,
                    1,
                    [&](DepartureOption option) {
                        if (option.route >= count || (selected && option.route != *selected))
                            throw std::runtime_error("departure accessed an unselected route");
                        ++calls;
                        return false;
                    },
                    [&] { ++work; },
                    selected);
                const auto expected = selected ? (*selected < count ? 1U : 0U) : count;
                if (result || calls != expected || work != expected)
                    throw std::runtime_error("departure selection changed work or callback scope");
                ++cases;
            }
    }
    std::cout << "departure selected range cases=" << cases << '\n';
}
inline void verify() {
    selectedRouteBounds();
    numericSeeds();
    substitutableEnumeration();
    coarseClockOptima();
    seedCoverage();
    coarseClockRefusals();
    chargedPrefixes();
}
} // namespace cbs_test::departure_search
