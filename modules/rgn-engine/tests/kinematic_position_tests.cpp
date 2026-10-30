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
using ProgressAxes = std::array<std::size_t, 2>;
constexpr std::array progressAxisPairs{ProgressAxes{0, 1},
                                       ProgressAxes{0, 2},
                                       ProgressAxes{1, 0},
                                       ProgressAxes{1, 2},
                                       ProgressAxes{2, 0},
                                       ProgressAxes{2, 1}};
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
void mixedComponentCase(std::size_t lost,
                        std::size_t moving,
                        float scale,
                        float step,
                        float positionSign,
                        float velocitySign) {
    rgn::Vec3 position{}, requested{};
    component(position, lost) = positionSign * .5F * scale;
    const float toward = velocitySign * std::numeric_limits<float>::infinity();
    const float gap = std::nextafter(component(position, lost), toward) - component(position, lost);
    component(requested, lost) = gap / (4 * step);
    component(requested, moving) = positionSign * .125F * scale;
    auto nominal = rgn::integrateKinematicPosition(position, requested, step);
    require(component(nominal, lost) == component(position, lost)
                && component(nominal, moving) != component(position, moving),
            "a moving coordinate does not prove that the requested tangent is representable");
    const float cap = .5F * scale;
    auto lifted = rgn::representableProgressVelocity(position, requested, cap, step);
    auto next = rgn::integrateKinematicPosition(position, lifted, step);
    require(component(next, lost) != component(position, lost), "lost component recovered");
    require(std::hypot(double(lifted.x), double(lifted.y), double(lifted.z)) <= double(cap),
            "the original speed ceiling is preserved");
    require(rgn::cross(requested, lifted) == rgn::Vec3{} && rgn::dot(requested, lifted) > 0,
            "one positive scale preserves the requested ray");
    require(rgn::permitsKinematicPosition(position, lifted, step, next),
            "lifted commands still require the exact rounded-integration certificate");
    require(rgn::representableProgressVelocity(position, requested, requested.length(), step)
                == requested,
            "an insufficient ceiling does not grant extra speed");
    auto already = requested;
    component(already, lost) = gap / step;
    require(rgn::representableProgressVelocity(position, already, cap, step) == already,
            "already representable components keep the original request");
    auto wholePosition = position;
    component(wholePosition, moving) = positionSign * .5F * scale;
    auto wholeRequest = requested;
    const auto otherToward = positionSign * std::numeric_limits<float>::infinity();
    const float otherGap = std::nextafter(component(wholePosition, moving), otherToward)
                           - component(wholePosition, moving);
    component(wholeRequest, moving) = otherGap / (4 * step);
    require(rgn::integrateKinematicPosition(wholePosition, wholeRequest, step) == wholePosition,
            "whole-vector lost-step control starts quantized");
    const auto wholeLift =
        rgn::representableProgressVelocity(wholePosition, wholeRequest, cap, step);
    require(rgn::integrateKinematicPosition(wholePosition, wholeLift, step) != wholePosition,
            "the historical whole-vector lift is preserved");
}
void subnormalComponentProgress() {

    const float quantum = std::numeric_limits<float>::denorm_min();
    std::size_t count{};
    for (const auto pair : progressAxisPairs)
        for (float step : {1.F / 128, 1.F / 64, 1.F / 32})
            for (float sign : {-1.F, 1.F}) {
                rgn::Vec3 position{}, requested{};
                component(position, pair[0]) = sign * 8 * quantum;
                const auto midpointVelocity =
                    static_cast<float>(double(quantum) / (2 * double(step)));
                component(requested, pair[0]) = -sign * std::nextafter(midpointVelocity, 0.F);
                component(requested, pair[1]) = .125F;
                auto nominal = rgn::integrateKinematicPosition(position, requested, step);
                require(component(nominal, pair[0]) == component(position, pair[0]),
                        "subnormal multiplication loses the requested coordinate");
                const auto lifted =
                    rgn::representableProgressVelocity(position, requested, .5F, step);
                auto next = rgn::integrateKinematicPosition(position, lifted, step);
                require(component(next, pair[0]) != component(position, pair[0]),
                        "the lift must clear the intermediate multiplication quantum");
                require(lifted.finite() && lifted.length() <= .5F,
                        "subnormal progress preserves the original ceiling");
                ++count;
            }
    require(count == 36, "all subnormal axis/sign/cadence variants executed");
    std::cout << "subnormal_component_variants=" << count << '\n';
}
void mixedComponentProgress() {

    std::size_t count{};
    for (const auto pair : progressAxisPairs)
        for (int exponent : {-30, -2, 0, 2, 30})
            for (float step : {1.F / 64, 1.F / 16, 1.F / 4})
                for (float positionSign : {-1.F, 1.F})
                    for (float velocitySign : {-1.F, 1.F}) {
                        mixedComponentCase(pair[0],
                                           pair[1],
                                           std::ldexp(1.F, exponent),
                                           step,
                                           positionSign,
                                           velocitySign);
                        ++count;
                    }
    require(count == 360, "all independent axis/sign/scale/cadence cases ran");
    const rgn::Vec3 requested{1, 0, 0};
    for (float invalid : {0.F,
                          -1.F,
                          std::numeric_limits<float>::infinity(),
                          std::numeric_limits<float>::quiet_NaN()})
        require(rgn::representableProgressVelocity({}, requested, 1, invalid) == requested,
                "invalid steps do not manufacture a replacement command");
    require(rgn::representableProgressVelocity({}, {}, 1, 1.F / 64) == rgn::Vec3{},
            "zero remains zero");
    const rgn::Vec3 subnormal{std::numeric_limits<float>::denorm_min(), 0, 0};
    require(rgn::representableProgressVelocity({5000, 5000, 0},
                                               subnormal,
                                               std::numeric_limits<float>::max(),
                                               std::numeric_limits<float>::min())
                .finite(),
            "bounded subnormal attempts stay finite without promising unconditional progress");
    std::cout << "mixed_component_variants=" << count
              << " cap_controls=360 representable_controls=360 whole_lost_controls=360\n";
}
} // namespace
int main() {
    try {
        mixedComponentProgress();
        subnormalComponentProgress();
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
