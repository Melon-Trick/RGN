#pragma once

#include <rgn/motion/control/cbs/earliest_departure.h>
#include <rgn/planning/core/query_failure.h>

#include <array>
#include <limits>
#include <stdexcept>
#include <tuple>

namespace cbs_test {
using DepartureOption = rgn::motion_detail::ReservationDepartureOption;

inline void departureWaitCapabilities() {
    using namespace rgn;
    for (unsigned flags = 0; flags < 32; ++flags) {
        NavigationPreparedReservation candidate;
        NavigationReservationRecoverySettings recovery;
        recovery.delayDeparture = (flags & 1U) != 0;
        recovery.braking = (flags & 2U) != 0;
        candidate.canWait = (flags & 4U) != 0;
        candidate.observed.velocity = {(flags & 8U) != 0 ? 1.F : 0.F, 0, 0};
        candidate.observed.acceleration = {0, (flags & 16U) != 0 ? 1.F : 0.F, 0};
        const bool expected = flags == 5;
        if (motion_detail::reservationCanHoldDeparture(candidate) != ((flags & 28U) == 4))
            throw std::runtime_error("physical hold capability depends on group policy");
        if (motion_detail::reservationCanDelay(candidate, recovery) != expected)
            throw std::runtime_error("departure wait capability disagrees with physical rest");
    }
    NavigationPreparedReservation candidate;
    candidate.canWait = true;
    candidate.observed.velocity = {-0.F, 0.F, -0.F};
    candidate.observed.acceleration = {0.F, -0.F, 0.F};
    const auto recovery = NavigationReservationRecoverySettings{}.delay().brake(false);
    if (!motion_detail::reservationCanDelay(candidate, recovery))
        throw std::runtime_error("signed zero changed the exact rest capability");
    for (const auto tiny : {Vec3{std::numeric_limits<float>::denorm_min(), 0, 0},
                            Vec3{0, std::numeric_limits<float>::denorm_min(), 0},
                            Vec3{0, 0, std::numeric_limits<float>::denorm_min()}}) {
        candidate.observed.velocity = tiny;
        if (motion_detail::reservationCanDelay(candidate, recovery))
            throw std::runtime_error("nonzero velocity was treated as rest");
        candidate.observed.velocity = {};
        candidate.observed.acceleration = tiny;
        if (motion_detail::reservationCanDelay(candidate, recovery))
            throw std::runtime_error("nonzero acceleration was treated as rest");
        candidate.observed.acceleration = {};
    }
}

// Independent finite enumeration for a second substitutable test oracle. Sort
// absolute arrival/route/tick directly; do not call the production ordering,
// delay-capability helper, lazy enumerator or minimum shortcut.
template <class Accept>
struct ExhaustiveDeparture {
    rgn::motion_detail::ReservationCandidateView agents;
    const rgn::NavigationReservationRecoverySettings& recovery;
    std::size_t maximum;
    double quantum;
    const Accept& accept;

    std::optional<DepartureOption>
    operator()(std::size_t agent,
               std::optional<DepartureOption> after,
               std::span<const rgn::coordination_detail::CbsFixedOccupancy> fixed,
               std::optional<DepartureOption> minimum,
               std::optional<std::size_t> selected = std::nullopt) const {
        const auto routes = agents.routes(agent);
        const auto key = [&](DepartureOption option) {
            const auto& points = routes[option.route].schedule.points;
            return std::tuple{points[points.size() - 2].seconds
                                  + static_cast<double>(option.tick) * quantum,
                              option.route,
                              option.tick};
        };
        std::optional<DepartureOption> best;
        for (std::size_t route = 0; route < routes.size(); ++route) {
            if (selected && route != *selected)
                continue;
            const auto& candidate = routes[route];
            const auto& state = candidate.observed;
            const bool rest = state.velocity.x == 0 && state.velocity.y == 0
                              && state.velocity.z == 0 && state.acceleration.x == 0
                              && state.acceleration.y == 0 && state.acceleration.z == 0;
            const auto limit =
                recovery.delayDeparture && !recovery.braking && candidate.canWait && rest ? maximum
                                                                                          : 0;
            for (std::size_t tick = 0; tick <= limit; ++tick) {
                const DepartureOption option{route, tick};
                if ((!after || key(*after) < key(option))
                    && (!minimum || key(option) >= key(*minimum)) && accept(agent, option, fixed)
                    && (!best || key(option) < key(*best)))
                    best = option;
            }
        }
        return best;
    }
};

inline void departureFiniteContracts() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    using Optional = std::optional<DepartureOption>;
    std::array<std::array<NavigationPreparedReservation, 3>, 2> storage;
    const std::array<NavigationPreparedReservationCatalog, 2> catalogs{
        {{storage[0]}, {storage[1]}}};
    const motion_detail::ReservationCandidateView agents(catalogs);
    const std::array<CbsFixedOccupancy, 2> fixed{{{0, {1, 2}}, {1, {2, 1}}}};
    const std::array<Optional, 4> exclusions{
        std::nullopt, DepartureOption{0, 0}, DepartureOption{1, 1}, DepartureOption{2, 3}};
    const std::array<std::optional<std::size_t>, 4> selected{
        std::nullopt, std::size_t{0}, std::size_t{1}, std::size_t{2}};
    std::size_t comparisons{};
    for (const double quantum : {.001, .125, 1000.})
        for (const double clock : {0., 1.e10}) {
            for (std::size_t agent = 0; agent < storage.size(); ++agent)
                for (std::size_t route = 0; route < storage[agent].size(); ++route) {
                    auto& candidate = storage[agent][route];
                    candidate.canWait = route != agent;
                    const double arrival = clock + (route == 2 ? 2 : 1) * quantum;
                    candidate.schedule.points = {{{}, clock}, {{}, arrival}, {{}, arrival + 1}};
                }
            for (const std::size_t maximum : {0U, 3U, 7U})
                for (const bool delay : {false, true})
                    for (const bool brake : {false, true}) {
                        const auto recovery =
                            NavigationReservationRecoverySettings{}.delay(delay).brake(brake);
                        for (unsigned pattern = 0; pattern < 4; ++pattern) {
                            const auto accept =
                                [&](std::size_t agent,
                                    DepartureOption option,
                                    std::span<const CbsFixedOccupancy> restrictions) {
                                    if (restrictions.data() != fixed.data()
                                        || restrictions.size() != fixed.size())
                                        throw std::runtime_error(
                                            "departure replaced borrowed occupancy restrictions");
                                    return pattern == 0
                                           || (pattern < 3
                                               && (agent + option.route + option.tick) % 3
                                                      == pattern - 1);
                                };
                            const auto expand = [] {};
                            const CbsEarliestDeparture actual(
                                agents, recovery, maximum, quantum, accept, expand);
                            const ExhaustiveDeparture expected{
                                agents, recovery, maximum, quantum, accept};
                            static_assert(CbsRoutedDepartureOracle<decltype(actual)>);
                            static_assert(CbsRoutedDepartureOracle<decltype(expected)>);
                            for (std::size_t agent = 0; agent < agents.size(); ++agent)
                                for (const auto after : exclusions)
                                    for (const auto minimum : exclusions)
                                        for (const auto route : selected) {
                                            ++comparisons;
                                            if (actual(agent, after, fixed, minimum, route)
                                                != expected(agent, after, fixed, minimum, route))
                                                throw std::runtime_error(
                                                    "departure lost the finite canonical optimum");
                                        }
                        }
                    }
        }
    if (comparisons != 36864)
        throw std::runtime_error("departure finite campaign lost configured axes");
}

inline void departureChargesAndControl() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    std::array<NavigationPreparedReservation, 1> storage;
    storage[0].canWait = true;
    storage[0].schedule.points = {{{}, 0}, {{}, 1}, {{}, 2}};
    const motion_detail::ReservationCandidateView agents(storage);
    const auto recovery = NavigationReservationRecoverySettings{}.delay().brake(false);
    std::array<DepartureOption, 8> tested{};
    std::size_t calls{}, work{}, cancelAt{};
    bool rejectMinimum{}, failAcceptance{};
    const auto accept =
        [&](std::size_t agent, DepartureOption option, std::span<const CbsFixedOccupancy> fixed) {
            if (agent != 0 || !fixed.empty())
                throw std::runtime_error("departure changed acceptance input");
            if (failAcceptance)
                throw query_detail::QueryFailure(PathStatus::budgetExceeded);
            tested.at(calls++) = option;
            return !rejectMinimum || option.tick != 1;
        };
    const auto expand = [&] {
        if (++work == cancelAt)
            throw query_detail::QueryFailure(PathStatus::cancelled);
    };
    const CbsEarliestDeparture oracle(agents, recovery, 3, .25, accept, expand);
    const auto first = oracle(0, std::nullopt, {}, DepartureOption{0, 1});
    if (first != DepartureOption{0, 1} || calls != 1 || work != 0)
        throw std::runtime_error("admitted minimum performed enumeration work");
    rejectMinimum = true;
    calls = work = 0;
    const auto second = oracle(0, std::nullopt, {}, DepartureOption{0, 1});
    if (second != DepartureOption{0, 2} || calls != 2 || work != 3
        || tested[0] != DepartureOption{0, 1} || tested[1] != DepartureOption{0, 2})
        throw std::runtime_error("rejected minimum changed charged exclusion order");
    for (cancelAt = 1; cancelAt <= 3; ++cancelAt) {
        calls = work = 0;
        bool cancelled{};
        try {
            static_cast<void>(oracle(0, std::nullopt, {}, DepartureOption{0, 1}));
        } catch (const query_detail::QueryFailure& error) {
            cancelled = error.status == PathStatus::cancelled;
        }
        if (!cancelled || work != cancelAt || calls != 1)
            throw std::runtime_error("departure continued beyond a charged cancellation");
    }
    failAcceptance = true;
    calls = work = 0;
    bool refused{};
    try {
        static_cast<void>(oracle(0, std::nullopt, {}, DepartureOption{0, 1}));
    } catch (const query_detail::QueryFailure& error) {
        refused = error.status == PathStatus::budgetExceeded;
    }
    if (!refused || work != 0 || calls != 0)
        throw std::runtime_error("departure swallowed a minimum acceptance refusal");
    const auto basic = [](std::size_t,
                          std::optional<DepartureOption>,
                          std::span<const CbsFixedOccupancy>,
                          std::optional<DepartureOption>) {
        return std::optional<DepartureOption>{};
    };
    const auto wrong = [](std::size_t,
                          std::optional<DepartureOption>,
                          std::span<const CbsFixedOccupancy>,
                          std::optional<DepartureOption>) { return false; };
    static_assert(CbsDepartureOracle<decltype(basic)>);
    static_assert(!CbsRoutedDepartureOracle<decltype(basic)>);
    static_assert(!CbsDepartureOracle<decltype(wrong)>);
}
} // namespace cbs_test
