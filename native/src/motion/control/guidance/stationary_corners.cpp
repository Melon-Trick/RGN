#include <rgn/motion/constraints/stationary_sphere_chord.h>
#include <rgn/motion/control/guidance/stationary_seed_geometry.h>
#include <rgn/motion/control/guidance/stationary_seeds.h>
#include <rgn/motion/control/navigation_stationary_ground.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace rgn::motion_detail {
void seedStationaryCorners(const NavigationStationaryGroundQuery& query, StationarySeedSink& sink) {
    // B observations: O(B) arithmetic, four structural corners per body, O(1)
    // scratch. Polls and each sink admission/certificate keep their own costs.
    for (const auto& body : query.obstacles) {
        sink.check();
        const auto c = stationarySphereCenter(body.position, body.centerOffset);
        const double bodySum =
            static_cast<double>(query.mover.radius) + static_cast<double>(body.radius);
        const auto base = bodySum + static_cast<double>(query.seedDeviation);
        const auto radius = base + stationarySeedReserve(base, stationarySphereMagnitude(c));
        for (const int x : {-1, 1})
            for (const int y : {-1, 1}) {
                const Vec3 point{
                    std::nextafter(
                        static_cast<float>(c[0] - static_cast<double>(query.mover.centerOffset.x)
                                           + x * radius),
                        static_cast<float>(x) * std::numeric_limits<float>::infinity()),
                    std::nextafter(
                        static_cast<float>(c[1] - static_cast<double>(query.mover.centerOffset.y)
                                           + y * radius),
                        static_cast<float>(y) * std::numeric_limits<float>::infinity()),
                    query.mover.position.z};
                sink.candidate(point);
            }
    }
}
} // namespace rgn::motion_detail
