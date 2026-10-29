#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/velocity_servo.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>

namespace rgn::test_lab::test {
struct ServoCounts {
    std::size_t cases{}, failures{};
    void check(bool value) noexcept { ++cases; failures += !value; }
};

inline void servoFixedPoints(ServoCounts& count) {
    for (float scale : {.5F, 1.F, 4.F})
        for (float sign : {-1.F, 1.F})
            for (const Vec3 axis : {Vec3{1,0,0}, Vec3{0,1,0}, Vec3{0,0,1}})
                for (float damping : {0.F, .25F, 1.F})
                    for (float step : {.125F, .25F, .5F}) {
                        const auto velocity = axis * (sign * scale);
                        const auto prepared = prepareVelocityServo(velocity, velocity*(1-damping*step),
                                                                    damping, 32, 2, step);
                        count.check(prepared.prepared() && prepared.force == Vec3{}
                                    && prepared.message == nullptr);
                    }
}

inline void servoFreeResponse(ServoCounts& count) {
    for (float scale : {.5F, 1.F, 2.F})
        for (float sign : {-1.F, 1.F})
            for (const Vec3 axis : {Vec3{1,0,0}, Vec3{0,1,0}, Vec3{0,0,1}})
                for (float step : {.125F, .25F})
                    for (float damping : {0.F, 2.F}) {
                        const auto current = axis * (2*sign*scale);
                        const auto target = axis * (3*sign*scale*(1-damping*step));
                        const auto prepared = prepareVelocityServo(current, target, damping, 32*scale, 2, step);
                        const auto integrated = (current + prepared.force*(step/2))*(1-damping*step);
                        count.check(prepared.prepared() && integrated == target);
                    }
}

inline void servoForceCaps(ServoCounts& count) {
    for (float scale : {.5F, 1.F, 2.F})
        for (float mass : {.25F, 2.F, 4.F})
            for (float sign : {-1.F, 1.F})
                for (const Vec3 axis : {Vec3{6,8,0}, Vec3{0,6,8}, Vec3{8,0,6}}) {
                    // A 6-8-10 request with a 5-unit interval cap has an exact
                    // 3-4-5 response. Permutations/signs keep the physical norm.
                    const auto prepared = prepareVelocityServo({}, axis*(sign*scale*.5F),
                                                                2, 20*scale, mass, .25F);
                    const auto expected = axis*(sign*scale*mass*2);
                    count.check(prepared.prepared() && prepared.force == expected
                                && std::hypot(double(prepared.force.x), double(prepared.force.y),
                                              double(prepared.force.z)) == double(20*scale*mass));
                }
}

inline void servoMassScaling(ServoCounts& count) {
    for (float mass : {.25F, .5F, 1.F, 2.F})
        for (float step : {.125F, .25F})
            for (float damping : {0.F, .25F, 1.F}) {
                const auto a = prepareVelocityServo({1,-2,3}, {2,1,-1}, damping, 8, mass, step);
                const auto b = prepareVelocityServo({1,-2,3}, {2,1,-1}, damping, 8, 2*mass, step);
                count.check(a.prepared() && b.prepared() && b.force == a.force*2
                            && a.force/mass == b.force/(2*mass));
            }
}

inline void servoTypedRefusals(ServoCounts& count) {
    count.check(!VelocityServoPreparation{}.prepared());
    for (float damping : {8.F, 16.F, std::numeric_limits<float>::infinity(),
                          std::numeric_limits<float>::quiet_NaN()}) {
        const auto prepared = prepareVelocityServo({}, {1,0,0}, damping, 8, 1, .125F);
        count.check(!prepared.prepared() && prepared.force == Vec3{} && prepared.message != nullptr
                    && prepared.failure == PhysicsStepFailure::invalidDampingResponse);
    }
    for (float value : {std::numeric_limits<float>::infinity(),
                        std::numeric_limits<float>::quiet_NaN()}) {
        const auto prepared = prepareVelocityServo({value,0,0}, {1,0,0}, 0, 8, 1, .125F);
        count.check(!prepared.prepared() && prepared.force == Vec3{} && prepared.message != nullptr
                    && prepared.failure == PhysicsStepFailure::unrepresentableVelocity);
    }
    const auto force = prepareVelocityServo({}, {1,0,0}, 0, 8,
                                            std::numeric_limits<float>::max(), .125F);
    count.check(!force.prepared() && force.force == Vec3{} && force.message != nullptr
                && force.failure == PhysicsStepFailure::unrepresentableForce);
}

inline bool velocityServoContracts() {
    std::array<ServoCounts, 5> counts{};
    servoFixedPoints(counts[0]);
    servoFreeResponse(counts[1]);
    servoForceCaps(counts[2]);
    servoMassScaling(counts[3]);
    servoTypedRefusals(counts[4]);
    bool valid = true;
    for (std::size_t i = 0; i < counts.size(); ++i) {
        std::cout << "velocity_servo_category=" << i << " cases=" << counts[i].cases
                  << " failures=" << counts[i].failures << '\n';
        valid = valid && counts[i].failures == 0;
    }
    return valid;
}
} // namespace rgn::test_lab::test
