#pragma once
#include <rgn/planning/coordination/contact_bands/fixed_probe.h>
#include <rgn/planning/coordination/contact_bands/following_probe.h>
#include <rgn/planning/coordination/contact_bands/probe_contract.h>
#include <rgn/planning/coordination/reservation_contact_band.h>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory_resource>
#include <stdexcept>
#include <utility>
#include <vector>

namespace cbs_following_contact_fixture {
using namespace rgn;
using namespace rgn::coordination_detail;
using Index = ReservationTrajectoryIndex;
using Points = std::vector<NavigationTimedPoint>;
struct Charge {
    void operator()() const {}
};
struct InvalidProbe {
    bool operator()(double, double, const Charge&) {
        return false;
    }
};
static_assert(ReservationContactBandProbeFactory<ReservationFixedContactProbeFactory, Charge>);
static_assert(ReservationContactBandProbeFactory<ReservationFollowingContactProbeFactory, Charge>);
static_assert(!ReservationContactBandProbe<InvalidProbe, Charge>);

inline Vec3 transform(float x, float y, float scale, bool rotate) {
    return rotate ? Vec3{(x * .8F - y * .6F) * scale, (x * .6F + y * .8F) * scale, 3 * scale}
                  : Vec3{x * scale, y * scale, 3 * scale};
}
inline std::pair<Points, Points>
crossing(float scale, bool rotate, bool reverse, unsigned density) {
    Points a, b;
    for (unsigned i = 0; i <= density; ++i) {
        const double time = 8. * static_cast<double>(i) / static_cast<double>(density);
        const auto coordinate = static_cast<float>(time) - 4.F;
        a.push_back({transform(coordinate, 0, scale, rotate), time});
        b.push_back({transform(0, coordinate, scale, rotate), time});
    }
    a.push_back({a.back().position, 12});
    b.push_back({b.back().position, 12});
    if (reverse)
        std::swap(a, b);
    return {a, b};
}
// Independent exhaustive segment enumeration, without the trajectory index.
inline bool contact(const Points& a, const Points& b, double delay, double radius) {
    for (std::size_t i = 1; i < a.size(); ++i) {
        auto af = a[i - 1], al = a[i];
        af.seconds += delay;
        al.seconds += delay;
        for (std::size_t j = 1; j < b.size(); ++j)
            if (firstConflict(af, al, b[j - 1], b[j], radius))
                return true;
    }
    return false;
}
inline void verify(const Points& a, const Points& b, std::uint64_t result, double radius) {
    for (unsigned bit = 1; bit < 64; ++bit)
        if ((result & (std::uint64_t{1} << bit)) && !contact(a, b, double(bit) / 64., radius))
            throw std::runtime_error("following published a false collision");
    if (result != (~std::uint64_t{} & ~std::uint64_t{1}))
        throw std::runtime_error(
            "positive following did not cross the stationary segment boundary");
}
inline void check(float scale, bool rotate, bool reverse, unsigned density) {
    const auto [a, b] = crossing(scale, rotate, reverse, density);
    const Index first(a, std::pmr::get_default_resource(), Charge{}, 0);
    const Index second(b, std::pmr::get_default_resource(), Charge{}, 1);
    const Index::View av{&first, 0, 16, true}, bv{&second, 0, 16, true};
    const double radius = static_cast<double>(scale);
    const auto hit = Index::conflict(av, bv, radius, Charge{});
    if (!hit)
        throw std::runtime_error("crossing has no initial contact");
    std::size_t work{};
    const auto result = ReservationContactBand::certify(
        av, bv, radius, *hit, 1. / 64., 0, 63, 1, 1, [&] { ++work; });
    verify(a, b, result, radius);
    std::cout << "following scale=" << scale << " rotate=" << rotate << " reverse=" << reverse
              << " density=" << density << " certified=" << std::popcount(result)
              << " work=" << work << '\n';
}
inline void orientations(float scale, unsigned density) {
    for (bool rotate : {false, true})
        for (bool reverse : {false, true})
            check(scale, rotate, reverse, density);
}
inline void run() {
    for (float scale : {.001F, 1.F, 10000.F})
        for (unsigned density : {256U, 512U, 1024U})
            orientations(scale, density);
    std::cout << "following=36 independent_segment_oracles=2268\n";
}
} // namespace cbs_following_contact_fixture
