#pragma once
#include <rgn/planning/coordination/contact_bands/following_probe.h>

#include <cmath>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <stdexcept>
#include <utility>
#include <vector>

namespace cbs_test::entry_prediction {
using namespace rgn;
using namespace rgn::coordination_detail;
using Index = ReservationTrajectoryIndex;
using Points = std::vector<NavigationTimedPoint>;
inline Vec3 transformed(float x, float y, float scale, bool rotate) {
    return rotate ? Vec3{(.8F * x - .6F * y) * scale, (.6F * x + .8F * y) * scale, 3 * scale}
                  : Vec3{x * scale, y * scale, 3 * scale};
}
inline std::pair<Points, Points> crossing(float scale, bool rotate, double speed, double origin) {
    Points a, b;
    for (unsigned i = 0; i <= 1024; ++i) {
        const double time = 8. * static_cast<double>(i) / 1024.;
        const float coordinate = static_cast<float>(time) - 4.F;
        a.push_back({transformed(coordinate, 0, scale, rotate), origin + time});
        b.push_back(
            {transformed(0, static_cast<float>(speed) * coordinate, scale, rotate), origin + time});
    }
    a.push_back({a.back().position, origin + 12});
    b.push_back({b.back().position, origin + 12});
    return {a, b};
}
inline double entry(double delay, double speed, double origin, bool first) {
    const double squared = speed * speed;
    const double root = std::sqrt(1 + squared - squared * delay * delay);
    return origin + 4 + (delay + (first ? -root : root)) / (1 + squared);
}
inline void check(float scale, bool rotate, bool reverse, bool held, double origin, double speed) {
    auto [a, b] = crossing(scale, rotate, speed, origin);
    const auto admit = [] {};
    const Index first(a, std::pmr::get_default_resource(), admit, reverse ? 1 : 0);
    const Index second(b, std::pmr::get_default_resource(), admit, reverse ? 0 : 1);
    const Index::View av{&first, .7, origin + 16, held}, bv{&second, 0, origin + 16, held};
    const auto hit =
        reverse ? Index::conflict(bv, av, scale, admit) : Index::conflict(av, bv, scale, admit);
    const double tolerance = 1.e-6 + 8 * std::numeric_limits<double>::epsilon() * std::abs(origin);
    if (!hit || std::abs(*hit - entry(.7, speed, origin, true)) > tolerance)
        throw std::runtime_error("first crossing differs from independent quadratic entry");
    auto probe = ReservationFollowingContactProbeFactory{}(av, bv, *hit, admit);
    std::size_t work{};
    const auto result = probe(.8, scale, [&] { ++work; });
    if (!result || *result < entry(.8, speed, origin, true) - tolerance
        || *result > entry(.8, speed, origin, false) + tolerance)
        throw std::runtime_error(
            "entry hint declined analytic contact or published outside contact interval");
    std::cout << "entry_prediction scale=" << scale << " rotate=" << rotate
              << " reverse=" << reverse << " held=" << held << " origin=" << origin
              << " speed=" << speed << " work=" << work << '\n';
}
inline void clocks(float scale, bool rotate, bool reverse, double speed) {
    for (bool held : {false, true})
        for (double origin : {0., std::ldexp(1., 40)})
            check(scale, rotate, reverse, held, origin, speed);
}
inline void orientations(float scale, double speed) {
    for (bool rotate : {false, true})
        for (bool reverse : {false, true})
            clocks(scale, rotate, reverse, speed);
}
inline void verify() {
    for (float scale : {.001F, 1.F, 10000.F})
        for (double speed : {.5, 1., 2.})
            orientations(scale, speed);
    std::cout << "entry_prediction_analytic=144 affine_crossings certified=passed\n";
}
} // namespace cbs_test::entry_prediction
