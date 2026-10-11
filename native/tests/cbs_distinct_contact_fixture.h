#pragma once

#include <rgn/planning/coordination/contact_bands/following_probe.h>
#include <rgn/planning/coordination/reservation_contact_band.h>
#include <rgn/planning/coordination/reservation_trajectory_index.h>

#include <cstddef>
#include <iostream>
#include <memory_resource>
#include <stdexcept>
#include <utility>

#include "cbs_following_contact_fixture.h"

namespace cbs_distinct_contact_fixture {
using namespace rgn::coordination_detail;
struct Interrupted {};

// A clear local probe fits in this admitted budget when its already-declined
// primary pair is not queried a second time. This does not establish clearance
// for arbitrary routes; the exhaustive segment oracle supplies that fact here.
inline void check(float scale, bool rotate, bool reverse) {
    const auto [a, b] = cbs_following_contact_fixture::crossing(scale, rotate, reverse, 32);
    const ReservationTrajectoryIndex first(a, std::pmr::get_default_resource(), [] {}, 0),
        second(b, std::pmr::get_default_resource(), [] {}, 1);
    const ReservationTrajectoryIndex::View av{&first, 0, 16, true}, bv{&second, 0, 16, true};
    const double radius = static_cast<double>(scale) / 128., delay = 1. / 64.;
    const auto seed = ReservationTrajectoryIndex::conflict(av, bv, radius, [] {});
    if (!seed || cbs_following_contact_fixture::contact(a, b, delay, radius))
        throw std::runtime_error("distinct-contact regression lacks a real seed or clear probe");
    auto probe = ReservationFollowingContactProbeFactory{}(av, bv, *seed, [] {});
    std::size_t work{};
    const auto charge = [&] {
        if (work == 11)
            throw Interrupted{};
        ++work;
    };
    try {
        if (probe(delay, radius, charge))
            throw std::runtime_error("clear shifted crossing produced a contact");
    } catch (const Interrupted&) {
        throw std::runtime_error("declined primary contact repeated under the admitted budget");
    }
}
inline void orientations(float scale) {
    for (bool rotate : {false, true})
        for (bool reverse : {false, true})
            check(scale, rotate, reverse);
}
// A neighbor can share exactly one primary segment. Different densities keep
// the long segment unchanged while its partner crosses a boundary. Such a pair
// has never been tested and must still receive its own exact leaf query.
inline void unequal(float scale, bool rotate, bool reverse, unsigned density) {
    auto [a, b] = cbs_following_contact_fixture::crossing(scale, rotate, false, density);
    b = {b.front(), b[b.size() - 2], b.back()};
    if (reverse)
        std::swap(a, b);
    const ReservationTrajectoryIndex first(a, std::pmr::get_default_resource(), [] {}, 0),
        second(b, std::pmr::get_default_resource(), [] {}, 1);
    const ReservationTrajectoryIndex::View av{&first, 0, 16, true}, bv{&second, 0, 16, true};
    const double radius = static_cast<double>(scale);
    const auto seed = ReservationTrajectoryIndex::conflict(av, bv, radius, [] {});
    if (!seed)
        throw std::runtime_error("unequal-density crossing has no seed");
    const auto result = ReservationContactBand::certify(
        av, bv, radius, *seed, 1. / 64., 0, 63, 1, 1, [] {});
    cbs_following_contact_fixture::verify(a, b, result, radius);
}
inline void unequalOrientations(float scale, unsigned density) {
    for (bool rotate : {false, true})
        for (bool reverse : {false, true})
            unequal(scale, rotate, reverse, density);
}
inline void run() {
    for (float scale : {.001F, 1.F, 10000.F}) {
        orientations(scale);
        for (unsigned density : {256U, 512U, 1024U})
            unequalOrientations(scale, density);
    }
    std::cout << "distinct_contact_regressions=12 exhaustive_clearance=passed budget=11\n";
    std::cout << "unequal_density_contacts=36 independent_segment_oracles=2268\n";
}
} // namespace cbs_distinct_contact_fixture
