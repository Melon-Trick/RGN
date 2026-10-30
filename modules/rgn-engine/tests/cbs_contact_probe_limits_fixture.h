#pragma once
#include <rgn/planning/coordination/contact_bands/fixed_probe.h>
#include <rgn/planning/coordination/contact_bands/following_probe.h>
#include <rgn/planning/coordination/contact_bands/positive_scan.h>
#include <rgn/planning/coordination/reservation_trajectory_index.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <stdexcept>

#include "cbs_following_contact_fixture.h"
#include "cbs_scratch_resource.h"

namespace cbs_contact_probe_limits_fixture {
using namespace rgn::coordination_detail;
using Index = ReservationTrajectoryIndex;
struct Interrupted {};
template <class Factory>
auto certify(Index::View a, Index::View b, double seconds, std::size_t& work, std::size_t limit) {
    return ReservationPositiveContactBand<Factory>::certify(
        a, b, 1., seconds, 1. / 64., 0, 63, 1, 1, [&] {
            if (work == limit)
                throw Interrupted{};
            ++work;
        });
}
template <class Factory>
void cancellation(Index::View a, Index::View b, double seconds, std::size_t total) {
    const std::array limits{std::size_t{0},
                            std::size_t{1},
                            std::size_t{3},
                            total / 4,
                            total / 2,
                            total * 3 / 4,
                            total - 1};
    for (const auto limit : limits) {
        std::size_t work{};
        bool interrupted{};
        try {
            static_cast<void>(certify<Factory>(a, b, seconds, work, limit));
        } catch (const Interrupted&) {
            interrupted = true;
        }
        if (!interrupted || work != limit)
            throw std::runtime_error("probe ignored cancellation admission");
    }
}
template <class Factory>
void check() {
    cbs_test::CbsScratchResource memory;
    const auto [a, b] = cbs_following_contact_fixture::crossing(1.F, false, false, 512);
    {
        const Index first(a, &memory, [] {}, 0), second(b, &memory, [] {}, 1);
        const auto allocations = memory.allocations, live = memory.liveBytes;
        memory.failAt = allocations + 1;
        const Index::View av{&first, 0, 16, true}, bv{&second, 0, 16, true};
        const auto seconds = Index::conflict(av, bv, 1., [] {});
        if (!seconds)
            throw std::runtime_error("limits crossing has no witness");
        std::size_t work{};
        const auto expected = certify<Factory>(av, bv, *seconds, work, 100000);
        cancellation<Factory>(av, bv, *seconds, work);
        std::size_t repeated{};
        if (certify<Factory>(av, bv, *seconds, repeated, work) != expected || repeated != work)
            throw std::runtime_error("cancelled probe changed its borrowed indices");
        if (memory.allocations != allocations || memory.liveBytes != live)
            throw std::runtime_error("query-local probe retained or allocated scratch");
    }
    if (memory.liveBytes)
        throw std::runtime_error("probe index scratch did not release");
}
inline void run() {
    check<ReservationFixedContactProbeFactory>();
    check<ReservationFollowingContactProbeFactory>();
    std::cout << "probe cancellation=14 query_allocations=0 release=passed fixed_bytes="
              << sizeof(ReservationFixedContactProbe)
              << " following_bytes=" << sizeof(ReservationFollowingContactProbe) << '\n';
}
} // namespace cbs_contact_probe_limits_fixture
