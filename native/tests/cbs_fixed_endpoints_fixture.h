#pragma once

#include <rgn/motion/control/cbs/fixed_endpoints.h>
#include <rgn/planning/core/query_failure.h>

#include <array>
#include <stdexcept>
#include <utility>

namespace cbs_test {
inline void fixedEndpointCertificates() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    for (const float scale : {.125F, 1.F, 1024.F}) {
        for (const std::size_t axis : {0U, 1U, 2U}) {
            for (const bool reverse : {false, true}) {
                std::array<NavigationPreparedReservation, 2> agents;
                const auto position = [=](float x) {
                    if (axis == 0)
                        return Vec3{1024 + x * scale, 16, -32};
                    if (axis == 1)
                        return Vec3{1024, 16 + x * scale, -32};
                    return Vec3{1024, 16, -32 + x * scale};
                };
                for (std::size_t a = 0; a < agents.size(); ++a) {
                    agents[a].execution.identity = 31 + a;
                    agents[a].execution.radius = scale;
                    agents[a].schedule.points = {
                        {position(float(a) * 4), 0}, {position(12), 2}, {position(12), 3}};
                }
                if (reverse)
                    std::swap(agents[0], agents[1]);
                std::size_t work{};
                const auto charge = [&] { ++work; };
                const motion_detail::ReservationCandidateView view(agents);
                const auto goal = cbsFixedEndpointConflict(view, 0, 7, 12, charge);
                if (!goal || goal->status != ReservationStatus::conflict || goal->seconds != 12
                    || goal->otherAgent != agents[1].execution.identity || work != 1)
                    throw std::runtime_error(
                        "CBS held-goal certificate lost scale/axis/order semantics");
                agents[1].schedule.points.front().position =
                    agents[0].schedule.points.front().position;
                const auto initial = cbsFixedEndpointConflict(view, 0, 0, 12, charge);
                if (!initial || initial->seconds != 0 || work != 2)
                    throw std::runtime_error(
                        "CBS initial certificate lost zero-time priority over held goals");
            }
        }
    }
}

inline void fixedEndpointCapabilities() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    std::array<NavigationPreparedReservation, 2> agents;
    agents[0].execution.identity = 11;
    agents[1].execution.identity = 12;
    for (auto& agent : agents)
        agent.execution.radius = .75F;
    agents[0].schedule.points = {{{-2, 0, 0}, 0}, {{2, 0, 0}, 2}, {{2, 0, 0}, 3}};
    agents[1].schedule.points = {{{2, 0, 0}, 0}, {{-2, 0, 0}, 2}, {{-2, 0, 0}, 3}};
    std::size_t work{};
    const auto charge = [&] { ++work; };
    const motion_detail::ReservationCandidateView fixed(agents);
    if (cbsFixedEndpointConflict(fixed, 0, 0, 8, charge) || work != 1)
        throw std::runtime_error("CBS endpoint probe purported to certify a moving crossing");
    agents[1].schedule.points.back().position = agents[0].schedule.points.back().position;
    std::array<NavigationPreparedReservationCatalog, 2> catalogs;
    catalogs[0].routes = std::span(agents).first(1);
    catalogs[1].routes = std::span(agents).last(1);
    catalogs[1].destination = NavigationReservationDestination{{2, 0, 0}, 1};
    if (cbsFixedEndpointConflict(
            motion_detail::ReservationCandidateView(catalogs), 0, 0, 8, charge))
        throw std::runtime_error("CBS region destinations were treated as fixed held goals");
    agents[1].schedule.points.front().position = {-0.25F, 0, 0};
    const auto held = cbsFixedEndpointConflict(fixed, 0, 0, 8, [] {});
    if (!held || held->seconds != 8)
        throw std::runtime_error("CBS separated initial bodies obscured the held-goal witness");
    const auto marginHit = cbsFixedEndpointConflict(fixed, .125F, 0, 8, charge);
    if (!marginHit || marginHit->seconds != 0)
        throw std::runtime_error(
            "CBS tracking margin tangency lost initial occupancy certification");
    bool cancelled = false;
    try {
        static_cast<void>(cbsFixedEndpointConflict(
            fixed, 0, 0, 8, [] { throw query_detail::QueryFailure(PathStatus::cancelled); }));
    } catch (const query_detail::QueryFailure& error) {
        cancelled = error.status == PathStatus::cancelled;
    }
    if (!cancelled || agents[0].execution.identity != 11 || agents[1].execution.radius != .75F)
        throw std::runtime_error("CBS endpoint probe swallowed control or mutated borrowed inputs");
}

inline void fixedEndpointPairAccounting() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    std::array<NavigationPreparedReservation, 4> agents;
    for (std::size_t a = 0; a < agents.size(); ++a) {
        const auto y = float(a) * 4;
        agents[a].execution.identity = 100 + a;
        agents[a].execution.radius = 1;
        agents[a].schedule.points = {{{-2, y, 0}, 0}, {{2, y, 0}, 2}, {{2, y, 0}, 3}};
    }
    std::size_t work{};
    const auto charge = [&] { ++work; };
    const motion_detail::ReservationCandidateView view(agents);
    if (cbsFixedEndpointConflict(view, 0, 0, 8, charge) || work != 6)
        throw std::runtime_error("CBS clear endpoints did not charge every unordered pair");
    agents[2].schedule.points.front().position = agents[0].schedule.points.front().position;
    work = 0;
    const auto first = cbsFixedEndpointConflict(view, 0, 0, 8, charge);
    if (!first || first->otherAgent != 102 || work != 2)
        throw std::runtime_error(
            "CBS endpoint witness changed lexicographic early exit/accounting");
}
} // namespace cbs_test
