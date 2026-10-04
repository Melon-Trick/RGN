#pragma once
#include <rgn/planning/coordination/contact_phases/chronological_first.h>
#include <rgn/planning/coordination/reservation_trajectory_index.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <iostream>
#include <memory_resource>
#include <optional>
#include <stdexcept>

#include "cbs_scratch_resource.h"
namespace cbs_test::contact_phase {
using namespace rgn;
using namespace rgn::coordination_detail;
// Independent, substitutable phase strategy: deliberately evaluate all ranges.
struct ExhaustivePhases {
    template <ReservationContactPhaseOracle Oracle>
    std::optional<double> operator()(bool firstWait, bool secondWait, const Oracle& oracle) const {
        std::optional<double> best;
        const auto remember = [&](ReservationContactPhase phase) {
            const auto value = oracle(phase);
            if (value && (!best || *value < *best))
                best = value;
        };
        if (firstWait) {
            remember({true, false});
            if (secondWait)
                remember({true, true});
        }
        if (secondWait)
            remember({false, true});
        remember({false, false});
        return best;
    }
};
struct Refusal : std::runtime_error {
    Refusal() : std::runtime_error("contact work budget") {}
};
static bool identical(std::optional<double> a, std::optional<double> b) {
    return a.has_value() == b.has_value()
           && (!a || std::bit_cast<std::uint64_t>(*a) == std::bit_cast<std::uint64_t>(*b));
}
static std::optional<double>
exhaustive(ReservationTrajectoryIndex::View a, ReservationTrajectoryIndex::View b, double radius) {
    std::optional<double> best;
    for (std::size_t first = 0; first < a.index->points().size(); ++first)
        for (std::size_t second = 0; second < b.index->points().size(); ++second) {
            const auto [af, al] = ReservationTrajectoryIndex::segment(a, first);
            const auto [bf, bl] = ReservationTrajectoryIndex::segment(b, second);
            const auto value = firstConflict(af, al, bf, bl, radius);
            if (value && (!best || *value < *best))
                best = value;
        }
    return best;
}
static auto
transform(std::array<NavigationTimedPoint, 4> points, float scale, bool turn, double clock) {
    for (auto& p : points) {
        const auto v = p.position;
        p.position =
            turn ? Vec3{-v.y * scale + 7 * scale, v.x * scale - 3 * scale, v.z * scale + 2 * scale}
                 : Vec3{v.x * scale, v.y * scale, v.z * scale};
        if (p.seconds == 0)
            p.seconds = clock;
        else
            p.seconds += clock;
    }
    return points;
}
inline void verify() {
    using Index = ReservationTrajectoryIndex;
    std::size_t focused{}, finite{}, phaseCases{}, contacts{};
    const std::array<double, 4> clocks{-8., -0., 0., 8.};
    // Physical regression: waiting contact precedes all both-moving overlaps. Its
    // original indexed first contact is unchanged; the two-read quota must now succeed.
    for (float scale : {.001F, 1.F, 1000.F})
        for (bool reverse : {false, true})
            for (bool turn : {false, true})
                for (double clock : {-8., 0., 8.}) {
                    const auto stationary = transform({NavigationTimedPoint{{0, 0, 0}, 0},
                                                       {{0, 0, 0}, 1},
                                                       {{0, 0, 0}, 2},
                                                       {{0, 0, 0}, 4}},
                                                      scale,
                                                      turn,
                                                      clock);
                    const auto moving = transform({NavigationTimedPoint{{-2, 0, 0}, 0},
                                                   {{0, 0, 0}, 1},
                                                   {{2, 0, 0}, 2},
                                                   {{2, 0, 0}, 4}},
                                                  scale,
                                                  turn,
                                                  clock);
                    Index a(
                        stationary, std::pmr::new_delete_resource(), [] {}, 0),
                        b(moving, std::pmr::new_delete_resource(), [] {}, 1);
                    Index::View av{&a, 2, clock + 8, true}, bv{&b, 0, clock + 8, true};
                    if (reverse)
                        std::swap(av, bv);
                    const auto expected = exhaustive(av, bv, .25 * static_cast<double>(scale));
                    std::size_t work{};
                    const auto hit = Index::conflict(av, bv, .25 * static_cast<double>(scale), [&] {
                        if (++work > 2)
                            throw Refusal{};
                    });
                    if (!expected || !identical(hit, expected) || work != 2)
                        throw std::runtime_error(
                            "earlier waiting contact changed its first hit or used a later phase");
                    ++focused;
                }
    const ChronologicalFirstReservationContact strategy;
    for (double startA : {-2., 0., 2.})
        for (double startB : {-2., 0., 2.})
            for (double delayA : {0., 1., 3.})
                for (double delayB : {0., 1., 3.})
                    for (double durationA : {1., 3.})
                        for (double durationB : {1., 3.})
                            for (unsigned mask = 0; mask < 16; ++mask)
                                for (unsigned salt = 0; salt < 4; ++salt) {
                                    std::array<std::optional<double>, 4> hits;
                                    std::optional<double> best;
                                    std::size_t calls{};
                                    for (unsigned phase = 0; phase < 4; ++phase) {
                                        const bool aw = phase < 2, bw = phase == 0 || phase == 2;
                                        const double af = aw ? startA : startA + delayA,
                                                     al = aw ? startA + delayA
                                                             : startA + delayA + durationA;
                                        const double bf = bw ? startB : startB + delayB,
                                                     bl = bw ? startB + delayB
                                                             : startB + delayB + durationB;
                                        const double begin = std::max(af, bf),
                                                     end = std::min(al, bl);
                                        if ((mask & (1U << phase)) && end > begin) {
                                            hits[phase] =
                                                std::lerp(begin,
                                                          end,
                                                          std::array<double, 4>{
                                                              0., .25, .5, 1.}[(salt + phase) % 4]);
                                            if (!best || *hits[phase] < *best)
                                                best = hits[phase];
                                        }
                                    }
                                    const auto oracle = [&](ReservationContactPhase p) {
                                        ++calls;
                                        return hits[p.firstWaiting ? (p.secondWaiting ? 0 : 1)
                                                                   : (p.secondWaiting ? 2 : 3)];
                                    };
                                    static_assert(
                                        ReservationFirstContactPhaseStrategy<decltype(strategy),
                                                                             decltype(oracle)>);
                                    if (!identical(strategy(delayA > 0, delayB > 0, oracle), best)
                                        || calls > 1 + static_cast<unsigned>(delayA > 0)
                                                       + static_cast<unsigned>(delayB > 0)
                                                       + static_cast<unsigned>(delayA > 0
                                                                               && delayB > 0))
                                        throw std::runtime_error("phase strategy changed temporal "
                                                                 "first-contact contract");
                                    ++phaseCases;
                                }
    const std::array<std::array<NavigationTimedPoint, 4>, 4> shapes{
        {{NavigationTimedPoint{{0, 0, 0}, 0}, {{0, 0, 0}, 1}, {{0, 0, 0}, 2}, {{0, 0, 0}, 4}},
         {NavigationTimedPoint{{-2, 0, 0}, 0}, {{0, 0, 0}, 1}, {{2, 0, 0}, 2}, {{2, 0, 0}, 4}},
         {NavigationTimedPoint{{0, -2, 0}, 0}, {{0, 0, 0}, 1}, {{0, 2, 0}, 2}, {{0, 2, 0}, 4}},
         {NavigationTimedPoint{{-2, -1, .5F}, 0},
          {{-.5F, 2, .5F}, 1},
          {{2, -1, .5F}, 2},
          {{2, -1, .5F}, 4}}}};
    for (float scale : {.001F, 1.F, 1000.F})
        for (bool turn : {false, true})
            for (const auto& aa : shapes)
                for (const auto& bb : shapes)
                    for (double clockA : clocks)
                        for (double clockB : clocks) {
                            const auto pa = transform(aa, scale, turn, clockA),
                                       pb = transform(bb, scale, turn, clockB);
                            CbsScratchResource memory;
                            Index a(pa, &memory, [] {}, 0), b(pb, &memory, [] {}, 1);
                            const auto allocations = memory.allocations;
                            for (double delayA : {0., .5, 2., 4.})
                                for (double delayB : {0., .5, 2., 4.})
                                    for (bool holdA : {false, true})
                                        for (bool holdB : {false, true})
                                            for (double radius : {.1, .4}) {
                                                const double horizon = std::max(clockA + 4 + delayA,
                                                                                clockB + 4 + delayB)
                                                                       + 2;
                                                const Index::View av{&a, delayA, horizon, holdA},
                                                    bv{&b, delayB, horizon, holdB};
                                                const double r =
                                                    radius * static_cast<double>(scale);
                                                const auto expected = exhaustive(av, bv, r),
                                                           value =
                                                               Index::conflict(av, bv, r, [] {});
                                                if (!identical(value, expected)
                                                    || !identical(
                                                        Index::conflict(
                                                            av, bv, r, [] {}, ExhaustivePhases{}),
                                                        expected))
                                                    throw std::runtime_error(
                                                        "indexed phase order changed exhaustive "
                                                        "first-contact bits");
                                                if (memory.allocations != allocations)
                                                    throw std::runtime_error(
                                                        "phase evaluation allocated scratch");
                                                if (value)
                                                    ++contacts;
                                                ++finite;
                                            }
                        }
    for (bool first : {false, true})
        for (bool second : {false, true}) {
            const auto count = 1U + static_cast<unsigned>(first) + static_cast<unsigned>(second)
                               + static_cast<unsigned>(first && second);
            for (unsigned stop = 1; stop <= count; ++stop) {
                bool refused{};
                unsigned calls{};
                const auto oracle = [&](ReservationContactPhase) -> std::optional<double> {
                    if (++calls == stop)
                        throw Refusal{};
                    return {};
                };
                try {
                    static_cast<void>(strategy(first, second, oracle));
                } catch (const Refusal&) {
                    refused = true;
                }
                if (!refused || calls != stop)
                    throw std::runtime_error("phase oracle refusal lost");
            }
        }
    std::cout
        << "focused=" << focused << " phase_cases=" << phaseCases << " physical_pairs=" << finite
        << " contacts=" << contacts
        << "; first-contact bits, origins, holds, delays, bodies, transforms and refusal passed\n";
}

} // namespace cbs_test::contact_phase
