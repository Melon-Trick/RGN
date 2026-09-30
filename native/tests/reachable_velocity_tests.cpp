#include <beyond_the_stars/motion/avoidance/reciprocal/plane.h>
#include <beyond_the_stars/motion/avoidance/reciprocal/reachable_velocity.h>
#include <beyond_the_stars/motion/constraints/kinematic_velocity_bounds.h>
#include <beyond_the_stars/motion/control/kinematic_position.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <array>
#include <cstddef>
#include <exception>
#include <iostream>
#include <stdexcept>

using namespace beyond_the_stars;
using namespace beyond_the_stars::avoidance_detail;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void narrowVelocitySlice(bool ground) {
    constexpr float dt = 1.F / 60.F;
    constexpr float lower = .01F, upper = .0100001F;
    ReciprocalMotion motion;
    motion.maximumSpeed = 3;
    motion.maximumAcceleration = 8;
    motion.maximumDeceleration = 12;
    motion.maximumJerk = 64;
    motion.maximumIterations = 512;
    std::array<Plane, 2> planes;
    planes[0].point = {lower, 0, 0};
    planes[0].normal = {1, 0, 0};
    planes[1].point = {upper, 0, 0};
    planes[1].normal = {-1, 0, 0};
    Vector3 result;
    std::size_t work{};
    require(reachableVelocity(planes,
                              {},
                              {},
                              {},
                              {-1, 0, 0},
                              ground ? Vector3{0, 0, 1} : Vector3{},
                              3,
                              motion,
                              dt,
                              result,
                              work),
            "empty rounded interior must not reject the original feasible velocity slice");
    const Vec3 velocity{result.x(), result.y(), result.z()};
    require(velocity.x >= lower && velocity.x <= upper && work <= motion.maximumIterations,
            "original halfspaces and work cap stay strict");
    require(motion_detail::permitsKinematicVelocity(velocity, {}, {}, 3, 8, 12, 64, dt)
                && permitsKinematicPosition(
                    {}, velocity, dt, integrateKinematicPosition({}, velocity, dt)),
            "fallback must pass the same physical float certificate");
    auto impossible = planes;
    impossible[1].point = {lower - .001F, 0, 0};
    require(!reachableVelocity(impossible, {}, {}, {}, {-1, 0, 0}, {}, 3, motion, dt, result, work)
                && work <= motion.maximumIterations,
            "truly incompatible original halfspaces must remain refused");
}
} // namespace
int main() {
    try {
        narrowVelocitySlice(false);
        narrowVelocitySlice(true);
        std::cout << "Narrow velocity slices retain exact physical certification\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
