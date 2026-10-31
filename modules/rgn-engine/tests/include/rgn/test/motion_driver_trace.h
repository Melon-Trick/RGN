#pragma once

#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <atomic>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace rgn::test {
// Ordered binary32 word digest for this fixture only, not a security hash or
// proof of universal numerical equivalence. Retain one row per configured fit.
struct MotionTraceDigest {
    std::uint64_t value{14695981039346656037ULL};
    void add(std::uint32_t word) noexcept {
        value = (value ^ word) * 1099511628211ULL;
    }
    void add(float word) noexcept {
        add(std::bit_cast<std::uint32_t>(word));
    }
    void add(Vec3 vector) noexcept {
        add(vector.x);
        add(vector.y);
        add(vector.z);
    }
    void add(const NavigationMotionState& state) noexcept {
        add(state.transform.translation);
        add(state.transform.forward);
        add(state.transform.up);
        add(state.linearVelocity);
        add(state.angularVelocity);
        add(state.engineSpeedRadians);
        add(static_cast<std::uint32_t>(state.gear));
    }
    void add(const NavigationMotionControl& c) noexcept {
        add(c.throttle);
        add(c.brake);
        add(c.steering);
        add(c.pitch);
        add(c.yaw);
        add(c.roll);
        add(c.lift);
    }
    void add(const NavigationMotionStep& step) noexcept {
        add(step.state);
        add(step.linearAcceleration);
        add(step.angularAcceleration);
        add(step.tractionUsage);
        add(step.rolloverRisk);
        add(static_cast<std::uint32_t>(step.stalled));
    }
};

// Diagnostics never affect the delegated model response. Atomic statistics are
// race-free; this fixture checks their ordering only under a serialized fit.
class TracedMotionModel final : public INavigationMotionModel {
public:
    explicit TracedMotionModel(const INavigationMotionModel& model) : model_(model) {}
    std::string_view name() const noexcept override {
        return model_.name();
    }
    bool valid() const noexcept override {
        return model_.valid();
    }
    NavigationMotionStep step(const NavigationMotionState& state,
                              const NavigationMotionControl& control,
                              const NavigationMotionEnvironment& environment,
                              float dt) const override {
        MotionTraceDigest input;
        input.add(state);
        input.add(control);
        input.add(environment.gravity);
        input.add(environment.surfaceNormal);
        input.add(environment.surfaceFriction);
        input.add(environment.fluidDensity);
        input.add(static_cast<std::uint32_t>(environment.grounded));
        input.add(dt);
        observe(input.value);
        calls_.fetch_add(1);
        const auto result = model_.step(state, control, environment, dt);
        MotionTraceDigest output;
        output.add(result);
        observe(output.value);
        return result;
    }
    std::size_t calls() const noexcept {
        return calls_.load();
    }
    std::uint64_t digest() const noexcept {
        return digest_.load();
    }

private:
    void observe(std::uint64_t word) const noexcept {
        auto previous = digest_.load();
        while (!digest_.compare_exchange_weak(previous, (previous ^ word) * 1099511628211ULL)) {}
    }
    const INavigationMotionModel& model_;
    mutable std::atomic_size_t calls_;
    mutable std::atomic_uint64_t digest_{14695981039346656037ULL};
};

inline void motionDriverTraceCase(const INavigationMotionModel& model,
                                  std::size_t index,
                                  float scale,
                                  float direction,
                                  int predictionSteps,
                                  bool flight) {
    TracedMotionModel traced{model};
    NavigationMotionDriverSettings settings;
    settings.predictionSteps = predictionSteps;
    settings.sweeps = 1;
    settings.horizon = .25F;
    NavigationMotionEnvironment environment;
    if (flight)
        environment.gravity = {};
    NavigationMotionState state;
    state.transform.translation = {scale, -scale, 2 * scale};
    state.transform.forward = {direction, 0, 0};
    state.linearVelocity = {.25F * scale * direction, 0, 0};
    const auto result = driveMotionModel(
        traced, settings, environment, state, {}, {scale * direction, .125F * scale, 0}, 1.F / 64);
    const auto sweeps = static_cast<std::size_t>(settings.sweeps);
    const auto predictions = static_cast<std::size_t>(settings.predictionSteps);
    const auto bound = (2 + std::size_t{7} * 9 * sweeps) * (predictions + 1) + 1;
    if (!result.motion.valid() || result.modelSteps != traced.calls() || result.modelSteps > bound)
        throw std::runtime_error("driver trace preserves valid response and actual bounded work");
    MotionTraceDigest final;
    final.add(result.motion);
    final.add(result.control);
    std::cout << "driver_trace case=" << index << " calls=" << traced.calls()
              << " digest=" << traced.digest() << " result=" << final.value << '\n';
}

inline void motionDriverTraceContracts() {
    const GroundVehicleMotionModel vehicle;
    const SixDofMotionModel flight;
    std::size_t index{};
    for (float scale : {.5F, 1.F, 2.F})
        for (float direction : {-1.F, 1.F})
            for (int steps : {1, 2, 4}) {
                motionDriverTraceCase(vehicle, index++, scale, direction, steps, false);
                motionDriverTraceCase(flight, index++, scale, direction, steps, true);
            }
}
} // namespace rgn::test
