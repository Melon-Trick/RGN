#include <rgn/motion/control/kinematic_position.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
float& component(rgn::Vec3& value, std::size_t axis) {
    if (axis == 0)
        return value.x;
    if (axis == 1)
        return value.y;
    return value.z;
}
} // namespace
int main() {
    try {
        constexpr std::array examples{std::array{-0x1.0563b8p4F, 0x1.da023ep0F},
                                      std::array{-0x1.2d586ep3F, 0x1.5da4bep-1F},
                                      std::array{-0x1.9a8c6p3F, 0x1.e2543ep-1F},
                                      std::array{-0x1.d5f7fap3F, 0x1.ef3bfep-5F},
                                      std::array{-0x1.ff1194p4F, 0x1.43123ep0F}};
        constexpr float dt = 0x1.111112p-6F;
        std::size_t variants{};
        for (const auto example : examples)
            for (std::size_t axis = 0; axis < 3; ++axis)
                for (float sign : {-1.F, 1.F})
                    for (int exponent : {-30, -2, 0, 2, 30}) {
                        rgn::Vec3 position{}, velocity{};
                        component(position, axis) = std::ldexp(sign * example[0], exponent);
                        component(velocity, axis) = std::ldexp(sign * example[1], exponent);
                        const auto next = rgn::integrateKinematicPosition(position, velocity, dt);
                        require(
                            rgn::permitsKinematicPosition(position, velocity, dt, next),
                            "published midpoint cannot reject its own mathematical rounding bound");
                        auto forged = next;
                        component(forged, axis) = std::nextafter(
                            component(forged, axis), std::numeric_limits<float>::infinity());
                        require(!rgn::permitsKinematicPosition(position, velocity, dt, forged),
                                "even adjacent endpoints must preserve exact published integration "
                                "identity");
                        ++variants;
                    }
        require(variants == 150, "all midpoint/sign/scale/axis variants executed");
        for (float invalid : {0.F,
                              -1.F,
                              std::numeric_limits<float>::infinity(),
                              std::numeric_limits<float>::quiet_NaN()})
            require(!rgn::permitsKinematicPosition({}, {}, invalid, {}),
                    "invalid time steps refuse");
        std::cout << "Kinematic position: 150 midpoint variants and forged endpoints passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
