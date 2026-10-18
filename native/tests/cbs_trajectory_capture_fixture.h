#pragma once

#include <rgn/motion/control/cbs/trajectory_capture.h>
#include <rgn/planning/core/query_failure.h>

#include <array>
#include <map>
#include <stdexcept>
#include <type_traits>
#include <utility>

#include "cbs_scratch_resource.h"

namespace cbs_test {
static_assert(
    std::is_same_v<decltype(std::declval<rgn::coordination_detail::ReservationPointReadView>()[0]),
                   rgn::NavigationTimedPoint>);
struct TrajectoryCaptureInputs {
    struct Occupant {
        float radius;
        std::vector<rgn::NavigationTimedPoint> points;
    };
    std::array<rgn::NavigationPreparedReservation, 3> routes;
    std::map<std::uint64_t, Occupant> retained;
    TrajectoryCaptureInputs() {
        routes[0].execution.identity = routes[1].execution.identity = 11;
        routes[2].execution.identity = 12;
        routes[0].schedule.points = {{{-2, 0, 0}, 0}, {{2, 0, 0}, 2}, {{2, 0, 0}, 3}};
        routes[1].schedule.points = {
            {{-2, 0, 0}, 0}, {{-2, 2, 0}, 1}, {{2, 0, 0}, 3}, {{2, 0, 0}, 4}};
        routes[2].schedule.points = {{{0, -2, 0}, 0}, {{0, 2, 0}, 2}, {{0, 2, 0}, 3}};
        retained.emplace(11, Occupant{.75F, routes[0].schedule.points});
        retained.emplace(31, Occupant{.125F, routes[2].schedule.points});
        retained.emplace(32, Occupant{.5F, {{{8, 0, 0}, 0}, {{8, 0, 0}, 4}}});
    }
    std::array<rgn::NavigationPreparedReservationCatalog, 2> catalogs() const {
        return {{{std::span(routes).first(2), std::nullopt},
                 {std::span(routes).last(1), std::nullopt}}};
    }
};

inline void trajectoryCaptureOwnership() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    static_assert(!std::is_copy_constructible_v<CbsTrajectoryCapture>);
    static_assert(std::is_nothrow_move_constructible_v<CbsTrajectoryCapture>);
    const TrajectoryCaptureInputs inputs;
    for (const bool reverse : {false, true}) {
        auto catalogs = inputs.catalogs();
        std::array<NavigationPreparedReservation, 2> fixed{inputs.routes[0], inputs.routes[2]};
        if (reverse) {
            std::swap(catalogs[0], catalogs[1]);
            std::swap(fixed[0], fixed[1]);
        }
        for (const bool catalog : {false, true}) {
            const auto agents = catalog ? motion_detail::ReservationCandidateView(catalogs)
                                        : motion_detail::ReservationCandidateView(fixed);
            const auto retained = captureCbsRetainedCapacity(
                agents, inputs.retained, {}, 64, std::pmr::get_default_resource());
            CbsScratchResource memory;
            std::size_t work{};
            {
                auto captured = captureCbsTrajectories(
                    agents, inputs.retained, retained, &memory, [&] { ++work; });
                std::size_t identity{}, expectedWork{}, routeCount{};
                for (std::size_t a = 0; a < agents.size(); ++a) {
                    if (captured.routes[a].get_allocator().resource() != &memory)
                        throw std::runtime_error(
                            "CBS nested index container escaped its PMR resource");
                    for (std::size_t r = 0; r < agents.routes(a).size(); ++r) {
                        const auto& index = captured.routes[a][r];
                        const auto points = agents.routes(a)[r].schedule.points;
                        if (index.identity() != identity++
                            || index.points().borrowedStorage() != points.borrowedStorage())
                            throw std::runtime_error(
                                "CBS route index identity or point borrow changed");
                        ++routeCount;
                        expectedWork += 2 * (points.size() - 1) - 1;
                    }
                }
                for (const auto& obstacle : captured.obstacles) {
                    const auto& source = inputs.retained.at(obstacle.identity);
                    if (retained.owns(obstacle.identity)
                        || obstacle.trajectory.identity() != identity++
                        || obstacle.radius != source.radius
                        || obstacle.trajectory.points().borrowedStorage() != source.points.data())
                        throw std::runtime_error(
                            "CBS retained index changed owner/order/radius/borrow");
                    expectedWork += 2 * (source.points.size() - 1) - 1;
                }
                if (captured.obstacles.size() != 2 || work != expectedWork
                    || memory.allocations
                           != 1 + agents.size() + routeCount + 1 + retained.thirdPartyAgents)
                    throw std::runtime_error("CBS index capture changed allocation or work count");
                const auto* points = captured.routes[0][0].points().borrowedStorage();
                const auto live = memory.liveBytes;
                const auto moved = std::move(captured);
                if (moved.routes[0][0].points().borrowedStorage() != points
                    || memory.liveBytes != live)
                    throw std::runtime_error(
                        "CBS moving index capture copied points or reallocated bounds");
            }
            if (memory.liveBytes != 0)
                throw std::runtime_error(
                    "CBS index capture retained spatial storage after destruction");
        }
    }
}

inline void trajectoryCaptureFailures() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    const TrajectoryCaptureInputs inputs;
    const auto catalogs = inputs.catalogs();
    const motion_detail::ReservationCandidateView agents(catalogs);
    const auto retained = captureCbsRetainedCapacity(
        agents, inputs.retained, {}, 64, std::pmr::get_default_resource());
    // Outer routes, two route containers, three route indices, obstacle
    // container and two retained indices: nine allocations, fifteen tree nodes.
    for (std::size_t failAt = 1; failAt <= 9; ++failAt) {
        CbsScratchResource memory;
        memory.failAt = failAt;
        bool refused{};
        try {
            static_cast<void>(
                captureCbsTrajectories(agents, inputs.retained, retained, &memory, [] {}));
        } catch (const std::bad_alloc&) {
            refused = true;
        }
        if (!refused || memory.allocations != failAt || memory.liveBytes != 0)
            throw std::runtime_error(
                "CBS partial index capture leaked on ordinary allocation failure");
    }
    for (std::size_t stopAt = 1; stopAt <= 15; ++stopAt) {
        CbsScratchResource memory;
        std::size_t work{};
        bool cancelled{};
        try {
            static_cast<void>(
                captureCbsTrajectories(agents, inputs.retained, retained, &memory, [&] {
                    if (++work == stopAt)
                        throw query_detail::QueryFailure(PathStatus::cancelled);
                }));
        } catch (const query_detail::QueryFailure& failure) {
            cancelled = failure.status == PathStatus::cancelled;
        }
        if (!cancelled || work != stopAt || memory.liveBytes != 0)
            throw std::runtime_error(
                "CBS partial index capture swallowed control or retained storage");
    }
}
} // namespace cbs_test
