#pragma once

#include <rgn/motion/control/cbs/indexed_occupant.h>
#include <rgn/motion/control/cbs/occupancy_admission.h>
#include <rgn/motion/control/cbs/physical_occupancy.h>
#include <rgn/planning/core/query_failure.h>

#include <array>
#include <stdexcept>
#include <utility>

namespace cbs_test {
struct OccupancyStub {
    rgn::coordination_detail::CbsOccupancyCheck value;
    rgn::coordination_detail::CbsOccupancyCheck
    check(std::size_t,
          rgn::motion_detail::ReservationDepartureOption,
          std::span<const rgn::coordination_detail::CbsFixedOccupancy>) const {
        return value;
    }
};
static_assert(rgn::coordination_detail::CbsOccupancyOracle<OccupancyStub>);

inline void occupancyDiagnostics() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    NavigationReservationCbsMetrics metrics;
    NavigationReservationRecovery result;
    result.conflict = {ReservationStatus::conflict, 71, 3};
    const auto accepted = [&](CbsOccupancyCheck value) {
        return acceptCbsOccupancy(OccupancyStub{value}, 0, {0, 0}, {}, metrics, result);
    };
    if (!accepted({true, std::nullopt}) || metrics.conflictWitnesses != 0
        || result.conflict.otherAgent != 71)
        throw std::runtime_error("CBS accepted occupancy changed diagnostics");
    if (accepted({false, std::nullopt}) || metrics.conflictWitnesses != 1
        || result.conflict.otherAgent != 71 || result.conflict.seconds != 3)
        throw std::runtime_error("CBS participant rejection replaced a retained witness");
    if (accepted({false, NavigationReservationConflict{ReservationStatus::conflict, 93, 0}})
        || metrics.conflictWitnesses != 2 || result.conflict.otherAgent != 93
        || result.conflict.seconds != 0 || result.status != PathStatus::invalidRequest)
        throw std::runtime_error("CBS retained rejection lost its zero-time witness");
    struct Interrupted {
        CbsOccupancyCheck check(std::size_t,
                                motion_detail::ReservationDepartureOption,
                                std::span<const CbsFixedOccupancy>) const {
            throw query_detail::QueryFailure(PathStatus::cancelled);
        }
    };
    bool cancelled{};
    try {
        static_cast<void>(acceptCbsOccupancy(Interrupted{}, 0, {0, 0}, {}, metrics, result));
    } catch (const query_detail::QueryFailure& failure) {
        cancelled = failure.status == PathStatus::cancelled;
    }
    if (!cancelled || metrics.conflictWitnesses != 2 || result.conflict.otherAgent != 93)
        throw std::runtime_error("CBS interrupted occupancy published a diagnostic");
}

inline void occupancyOrderAndCharges() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    using Index = ReservationTrajectoryIndex;
    std::array<NavigationPreparedReservation, 2> agents;
    for (auto& agent : agents) {
        agent.execution.radius = 1;
        agent.schedule.points = {{{-2, 0, 0}, 0}, {{2, 0, 0}, 2}, {{2, 0, 0}, 3}};
    }
    auto* memory = std::pmr::get_default_resource();
    std::array<Index, 2> indices{Index(
                                     agents[0].schedule.points, memory, [] {}, 0),
                                 Index(agents[1].schedule.points, memory, [] {}, 1)};
    std::array<CbsIndexedOccupant, 2> obstacles{
        CbsIndexedOccupant{91,
                           .375F,
                           Index(
                               agents[0].schedule.points, memory, [] {}, 2)},
        CbsIndexedOccupant{92, .5F, Index(agents[1].schedule.points, memory, [] {}, 3)}};
    const auto indexed = [&](std::size_t agent, motion_detail::ReservationDepartureOption option) {
        return Index::View{&indices[agent], double(option.tick) * .25, 8, true};
    };
    struct Query {
        Index::View first, second;
        rgn::framework_detail::LinearRadiusSum radius;
    };
    std::array<Query, 3> queries{};
    std::size_t calls{}, work{}, hitAt{};
    bool cancel{};
    const auto expand = [&] {
        if (cancel)
            throw query_detail::QueryFailure(PathStatus::cancelled);
        ++work;
    };
    const auto conflict = [&](Index::View first,
                              Index::View second,
                              rgn::framework_detail::LinearRadiusSum radius,
                              const auto& charge) {
        charge();
        queries.at(calls++) = {first, second, radius};
        return calls == hitAt ? std::optional<double>{0} : std::nullopt;
    };
    const CbsPhysicalOccupancy oracle(motion_detail::ReservationCandidateView(agents),
                                      std::span<const CbsIndexedOccupant>(obstacles),
                                      .25F,
                                      indexed,
                                      conflict,
                                      expand);
    static_assert(CbsOccupancyOracle<decltype(oracle)>);
    const std::array<CbsFixedOccupancy, 2> restrictions{{{0, {0, 7}}, {1, {0, 3}}}};
    auto check = oracle.check(0, {0, 2}, restrictions);
    if (!check.accepted || check.retainedConflict || calls != 3 || work != 3
        || queries[0].first.index != &indices[0] || queries[0].first.delay != .5
        || queries[0].first.horizon != 8 || !queries[0].first.held
        || queries[0].second.index != &obstacles[0].trajectory || queries[0].second.held
        || queries[0].radius.exactScalar() != 1.625 || queries[1].radius.exactScalar() != 1.75
        || queries[2].second.index != &indices[1] || queries[2].second.delay != .75
        || queries[2].radius.exactScalar() != 2.5)
        throw std::runtime_error("CBS occupancy changed order, holds, margins or charges");
    for (hitAt = 1; hitAt <= 3; ++hitAt) {
        calls = work = 0;
        check = oracle.check(0, {0, 2}, restrictions);
        if (check.accepted || calls != hitAt || work != hitAt
            || bool(check.retainedConflict) != (hitAt < 3)
            || (check.retainedConflict
                && (check.retainedConflict->otherAgent != 90 + hitAt
                    || check.retainedConflict->seconds != 0)))
            throw std::runtime_error("CBS occupancy lost ordered early exit or witness source");
    }
    cancel = true;
    bool cancelled{};
    try {
        static_cast<void>(oracle.check(0, {0, 2}, restrictions));
    } catch (const query_detail::QueryFailure& failure) {
        cancelled = failure.status == PathStatus::cancelled;
    }
    if (!cancelled || agents[0].execution.radius != 1 || obstacles[0].identity != 91)
        throw std::runtime_error("CBS occupancy swallowed control or mutated borrowed storage");
}

inline void physicalOccupancyCertificates() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    using Index = ReservationTrajectoryIndex;
    for (const float scale : {.125F, 1.F, 1024.F}) {
        for (const std::size_t axis : {0U, 1U, 2U}) {
            for (const bool reverse : {false, true}) {
                const auto position = [=](float x, float y) {
                    if (axis == 0)
                        return Vec3{1024 + x * scale, 16 + y * scale, -32};
                    if (axis == 1)
                        return Vec3{1024, 16 + x * scale, -32 + y * scale};
                    return Vec3{1024 + y * scale, 16, -32 + x * scale};
                };
                std::array<NavigationPreparedReservation, 2> agents;
                agents[0].schedule.points = {
                    {position(-2, 0), 0}, {position(2, 0), 2}, {position(2, 0), 3}};
                agents[1].schedule.points = {
                    {position(0, -2), 0}, {position(0, 2), 2}, {position(0, 2), 3}};
                for (auto& agent : agents)
                    agent.execution.radius = .125F * scale;
                if (reverse)
                    std::swap(agents[0], agents[1]);
                auto* memory = std::pmr::get_default_resource();
                std::array<Index, 2> indices{Index(
                                                 agents[0].schedule.points, memory, [] {}, 0),
                                             Index(agents[1].schedule.points, memory, [] {}, 1)};
                std::size_t work{};
                const auto charge = [&] { ++work; };
                const auto indexed = [&](std::size_t agent,
                                         motion_detail::ReservationDepartureOption option) {
                    return Index::View{&indices[agent], double(option.tick) * .5, 8, true};
                };
                const auto query = [](Index::View first,
                                      Index::View second,
                                      rgn::framework_detail::LinearRadiusSum radius,
                                      const auto& expand) {
                    return Index::conflict(first, second, radius, expand);
                };
                const motion_detail::ReservationCandidateView view(agents);
                const CbsPhysicalOccupancy participants(view,
                                                        std::span<const CbsIndexedOccupant>{},
                                                        .0625F * scale,
                                                        indexed,
                                                        query,
                                                        charge);
                const std::array<CbsFixedOccupancy, 1> crossing{{{1, {0, 0}}}};
                const std::array<CbsFixedOccupancy, 1> delayed{{{1, {0, 8}}}};
                const auto collision = participants.check(0, {0, 0}, crossing);
                const auto separated = participants.check(0, {0, 0}, delayed);
                std::array<CbsIndexedOccupant, 1> obstacles{CbsIndexedOccupant{
                    99, .125F * scale, Index(agents[1].schedule.points, memory, [] {}, 2)}};
                const CbsPhysicalOccupancy retained(view,
                                                    std::span<const CbsIndexedOccupant>(obstacles),
                                                    .0625F * scale,
                                                    indexed,
                                                    query,
                                                    charge);
                const auto hit = retained.check(0, {0, 0}, {});
                const auto expected = Index::conflict(
                    indexed(0, {0, 0}), {&obstacles[0].trajectory}, .3125 * double(scale), [] {});
                if (collision.accepted || collision.retainedConflict || !separated.accepted
                    || !hit.retainedConflict || hit.retainedConflict->otherAgent != 99
                    || hit.retainedConflict->seconds != expected || work == 0)
                    throw std::runtime_error(
                        "CBS physical certificate changed under scale/axis/order");
            }
        }
    }
}
} // namespace cbs_test
