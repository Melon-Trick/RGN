#pragma once
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/motion/models/motion_model_validation.h>
#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <atomic>
#include <cstddef>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace rgn::test::rollout_contract {
using namespace motion_detail;
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
inline bool sameState(const NavigationMotionState& a, const NavigationMotionState& b) {
    return a.transform.translation == b.transform.translation
           && a.transform.forward == b.transform.forward && a.transform.up == b.transform.up
           && a.linearVelocity == b.linearVelocity && a.angularVelocity == b.angularVelocity
           && a.engineSpeedRadians == b.engineSpeedRadians && a.gear == b.gear;
}
inline bool sameStep(const NavigationMotionStep& a, const NavigationMotionStep& b) {
    return sameState(a.state, b.state) && a.linearAcceleration == b.linearAcceleration
           && a.angularAcceleration == b.angularAcceleration && a.tractionUsage == b.tractionUsage
           && a.rolloverRisk == b.rolloverRisk && a.stalled == b.stalled;
}
inline bool sameControl(const NavigationMotionControl& a, const NavigationMotionControl& b) {
    return a.throttle == b.throttle && a.brake == b.brake && a.steering == b.steering
           && a.pitch == b.pitch && a.yaw == b.yaw && a.roll == b.roll && a.lift == b.lift;
}

// Independent test implementation of the same rollout contract. It owns a
// fresh value cursor per branch; no production adapter/helper is called.
class IndependentRollout final : public IMotionDriverRollout {
public:
    explicit IndependentRollout(const INavigationMotionModel& model) : model_(model) {}
    bool valid() const noexcept override {
        return model_.valid();
    }
    MotionDriverPrediction evaluate(const MotionDriverRolloutInput& input,
                                    const NavigationMotionControl& control,
                                    std::size_t& work) const override {
        auto cursor = input.state;
        for (int i = 0; i < input.settings.predictionSteps; ++i) {
            ++work;
            const auto step = model_.step(cursor,
                                          control,
                                          input.environment,
                                          input.settings.horizon
                                              / static_cast<float>(input.settings.predictionSteps));
            requireValidMotionStep(step);
            cursor = step.state;
        }
        return {cursor, immediate(input, control, work)};
    }
    NavigationMotionStep immediate(const MotionDriverRolloutInput& input,
                                   const NavigationMotionControl& control,
                                   std::size_t& work) const override {
        ++work;
        const auto step = model_.step(input.state, control, input.environment, input.deltaTime);
        requireValidMotionStep(step);
        return step;
    }

private:
    const INavigationMotionModel& model_;
};

inline void
branchCase(const INavigationMotionModel& model, float scale, int steps, std::size_t& cases) {
    NavigationMotionDriverSettings settings;
    settings.predictionSteps = steps;
    settings.horizon = .25F;
    NavigationMotionEnvironment env;
    env.gravity = {};
    NavigationMotionState state;
    state.transform.translation = {scale, -scale, 2 * scale};
    state.linearVelocity = {scale * .25F, 0, 0};
    const auto original = state;
    const MotionDriverRolloutInput input{settings, env, state, 1.F / 64};
    NavigationMotionControl control;
    control.throttle = .25F;
    control.lift = .125F;
    auto expected = state;
    for (int i = 0; i < steps; ++i)
        expected =
            model.step(expected, control, env, settings.horizon / static_cast<float>(steps)).state;
    const auto immediate = model.step(state, control, env, input.deltaTime);
    const StatelessMotionDriverRollout adapter{model};
    const IndependentRollout other{model};
    for (const IMotionDriverRollout* implementation :
         {static_cast<const IMotionDriverRollout*>(&adapter),
          static_cast<const IMotionDriverRollout*>(&other)}) {
        std::size_t work = 17;
        const auto prediction = implementation->evaluate(input, control, work);
        const auto repeated = implementation->evaluate(input, control, work);
        const auto selected = implementation->immediate(input, control, work);
        require(sameState(prediction.horizon, expected) && sameStep(prediction.immediate, immediate)
                    && sameState(repeated.horizon, expected)
                    && sameStep(repeated.immediate, immediate) && sameStep(selected, immediate)
                    && sameState(state, original)
                    && work == 17 + 2 * static_cast<std::size_t>(steps + 1) + 1,
                "both rollout implementations reset branches, preserve source and accumulate work");
        ++cases;
    }
}
inline void fitCase(const INavigationMotionModel& model,
                    float scale,
                    float sign,
                    bool constrained,
                    std::size_t& cases) {
    NavigationMotionDriverSettings settings;
    settings.sweeps = 1;
    settings.predictionSteps = 2;
    NavigationMotionEnvironment env;
    NavigationMotionState state;
    state.transform.forward = {sign, 0, 0};
    state.linearVelocity = {sign * scale * .25F, 0, 0};
    NavigationAgentProfile profile;
    profile.maximumSpeed = 2 * scale;
    profile.maximumAcceleration = 8 * scale;
    profile.maximumDeceleration = 8 * scale;
    profile.maximumJerk = 64 * scale;
    MotionDriverTarget target{
        {sign * scale, .125F * scale, 0}, {sign, 0, 0}, {}, constrained ? &profile : nullptr, {}};
    const StatelessMotionDriverRollout adapter{model};
    const IndependentRollout other{model};
    const auto a = driveMotionTarget(adapter, settings, env, state, {}, target, 1.F / 64);
    const auto b = driveMotionTarget(other, settings, env, state, {}, target, 1.F / 64);
    require(
        a.admissible == b.admissible && a.result.modelSteps == b.result.modelSteps
            && sameStep(a.result.motion, b.result.motion)
            && sameControl(a.result.control, b.result.control),
        "shared objective and constrained search are independent of the rollout implementation");
    ++cases;
}
class CallbackFailure final : public std::runtime_error {
public:
    CallbackFailure() : std::runtime_error("rollout callback witness") {}
};
// Test-only fault delivery at a chosen integration in one serialized operation;
// never a reusable physical model. Diagnostics do not simulate a host body.
class FaultModel final : public INavigationMotionModel {
public:
    std::size_t failAt{};
    bool invalidOutput{};
    bool available{true};
    mutable std::atomic_size_t calls;
    mutable std::atomic_size_t validityChecks;
    std::string_view name() const noexcept override {
        return "rollout-fault-witness";
    }
    bool valid() const noexcept override {
        ++validityChecks;
        return available;
    }
    NavigationMotionStep step(const NavigationMotionState& state,
                              const NavigationMotionControl&,
                              const NavigationMotionEnvironment&,
                              float) const override {
        const auto count = ++calls;
        if (count == failAt && !invalidOutput)
            throw CallbackFailure{};
        NavigationMotionStep result;
        result.state = state;
        if (count == failAt)
            result.state.linearVelocity.x = std::numeric_limits<float>::quiet_NaN();
        return result;
    }
};
template <class Rollout>
void failureCases(std::size_t& exceptions, std::size_t& invalid) {
    NavigationMotionDriverSettings settings;
    settings.predictionSteps = 4;
    NavigationMotionEnvironment env;
    NavigationMotionState state;
    const MotionDriverRolloutInput input{settings, env, state, .015625F};
    for (bool badOutput : {false, true})
        for (std::size_t stop = 1; stop <= 5; ++stop) {
            FaultModel model;
            model.failAt = stop;
            model.invalidOutput = badOutput;
            const Rollout rollout{model};
            std::size_t work = 11;
            bool caught{};
            try {
                static_cast<void>(rollout.evaluate(input, {}, work));
            } catch (const CallbackFailure&) {
                caught = !badOutput;
            } catch (const std::runtime_error&) {
                caught = badOutput;
            }
            require(caught && model.calls == stop && work == 11 + stop,
                    "every failing horizon/immediate integration is charged and publishes no "
                    "prediction");
            if (badOutput)
                ++invalid;
            else
                ++exceptions;
        }
}
template <class Rollout>
void validationCases(std::size_t& refusals) {
    for (int fault = 0; fault < 10; ++fault) {
        NavigationMotionDriverSettings settings;
        NavigationMotionEnvironment env;
        NavigationMotionState state;
        NavigationMotionControl control;
        MotionDriverTarget target{{1, 0, 0}, {1, 0, 0}, {}};
        float dt = .015625F;
        FaultModel model;
        const auto nan = std::numeric_limits<float>::quiet_NaN();
        switch (fault) {
            case 0:
                settings.horizon = nan;
                break;
            case 1:
                settings.predictionSteps = 0;
                break;
            case 2:
                model.available = false;
                break;
            case 3:
                target.velocity.x = nan;
                break;
            case 4:
                target.forward.x = nan;
                break;
            case 5:
                target.angularVelocity.x = nan;
                break;
            case 6:
                env.gravity.x = nan;
                break;
            case 7:
                state.linearVelocity.x = nan;
                break;
            case 8:
                control.throttle = 2;
                break;
            case 9:
                dt = 0;
                break;
            default:
                throw std::logic_error("unknown rollout validation fixture");
        }
        const Rollout rollout{model};
        bool caught{};
        try {
            static_cast<void>(
                driveMotionTarget(rollout, settings, env, state, control, target, dt));
        } catch (const std::invalid_argument&) {
            caught = true;
        }
        require(caught && model.calls == 0 && model.validityChecks == (fault < 2 ? 0U : 1U),
                "shared request validation preserves short-circuit ordering and refuses before "
                "integration");
        ++refusals;
    }
}
inline void run() {
    const SixDofMotionModel flight;
    const GroundVehicleMotionModel vehicle;
    std::size_t branches{}, fits{}, exceptions{}, invalid{}, refusals{};
    for (float scale : {.5F, 1.F, 2.F}) {
        for (int steps : {1, 2, 4}) {
            branchCase(flight, scale, steps, branches);
            branchCase(vehicle, scale, steps, branches);
        }
        for (float sign : {-1.F, 1.F})
            for (bool constrained : {false, true}) {
                fitCase(flight, scale, sign, constrained, fits);
                fitCase(vehicle, scale, sign, constrained, fits);
            }
    }
    failureCases<StatelessMotionDriverRollout>(exceptions, invalid);
    failureCases<IndependentRollout>(exceptions, invalid);
    validationCases<StatelessMotionDriverRollout>(refusals);
    validationCases<IndependentRollout>(refusals);
    std::cout << "rollout_contract branch_work=" << branches << " substituted_fits=" << fits
              << " exceptions=" << exceptions << " invalid_steps=" << invalid
              << " entry_refusals=" << refusals << '\n';
    require(branches == 36 && fits == 24 && exceptions == 10 && invalid == 10 && refusals == 20,
            "all five rollout contract categories execute");
}
} // namespace rgn::test::rollout_contract
