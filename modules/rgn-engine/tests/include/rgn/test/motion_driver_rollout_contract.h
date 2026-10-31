#pragma once
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/motion/models/motion_model_validation.h>
#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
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
class FailureConstraint final : public IMotionDriverConstraint {
public:
    double value{};
    std::size_t throwAt{};
    mutable std::size_t calls{};
    double
    violation(const NavigationMotionState&, const NavigationMotionStep&, float) const override {
        ++calls;
        if (calls == throwAt)
            throw CallbackFailure{};
        return value;
    }
};
// Independent policy adapter: reuse the owning derivative contract, not the
// driver's private policy/objective or search implementation.
class VelocityConstraint final : public IMotionDriverConstraint {
public:
    explicit VelocityConstraint(const MotionDriverTarget& target) : target_(target) {}
    double violation(const NavigationMotionState& source,
                     const NavigationMotionStep& candidate,
                     float dt) const override {
        return drivenVelocityViolation(*target_.limits,
                                       source.linearVelocity,
                                       target_.observedAcceleration,
                                       candidate.state.linearVelocity,
                                       dt);
    }

private:
    const MotionDriverTarget& target_;
};
inline void constraintParity(const INavigationMotionModel& model, float scale, float sign) {
    NavigationMotionDriverSettings settings;
    settings.predictionSteps = 1;
    settings.sweeps = 1;
    NavigationMotionEnvironment environment;
    NavigationMotionState source;
    source.transform.forward = {sign, 0, 0};
    source.linearVelocity = {sign * .25F * scale, 0, 0};
    NavigationAgentProfile limits;
    limits.maximumSpeed = 2 * scale;
    limits.maximumAcceleration = limits.maximumDeceleration = 8 * scale;
    limits.maximumJerk = 64 * scale;
    const MotionDriverTarget target{
        {sign * scale, .125F * scale, 0}, {sign, 0, 0}, {}, &limits, {}};
    const StatelessMotionDriverRollout rollout{model};
    const VelocityConstraint constraint{target};
    const auto original =
        driveMotionTarget(rollout, settings, environment, source, {}, target, 1.F / 64);
    const auto composed =
        driveMotionTarget(rollout, settings, environment, source, {}, target, 1.F / 64, constraint);
    FailureConstraint permissive;
    const auto guarded =
        driveMotionTarget(rollout, settings, environment, source, {}, target, 1.F / 64, permissive);
    require(original.admissible == guarded.admissible
                && original.result.modelSteps == guarded.result.modelSteps
                && sameStep(original.result.motion, guarded.result.motion)
                && sameControl(original.result.control, guarded.result.control),
            "an additional permissive policy cannot weaken the declared native dynamics");

    require(original.admissible == composed.admissible
                && original.result.modelSteps == composed.result.modelSteps
                && sameStep(original.result.motion, composed.result.motion)
                && sameControl(original.result.control, composed.result.control),
            "explicit and default dynamic policies preserve fit, work and complete result");
}
class LinearConstraintModel final : public INavigationMotionModel {
public:
    explicit LinearConstraintModel(float scale) : scale_(scale) {}
    std::string_view name() const noexcept override {
        return "constraint-linear-fixture";
    }
    bool valid() const noexcept override {
        return true;
    }
    NavigationMotionStep step(const NavigationMotionState& source,
                              const NavigationMotionControl& control,
                              const NavigationMotionEnvironment&,
                              float dt) const override {
        NavigationMotionStep result;
        result.state = source;
        result.state.linearVelocity =
            Vec3{control.throttle, control.steering, control.lift} * scale_;
        result.state.transform.translation += result.state.linearVelocity * dt;
        result.linearAcceleration = (result.state.linearVelocity - source.linearVelocity) / dt;
        return result;
    }

private:
    float scale_;
};
// A source-relative, directed half-space is a computational test oracle, not a
// world certificate or Ground-specific geometry embedded in the driver.
class PlaneConstraint final : public IMotionDriverConstraint {
public:
    PlaneConstraint(Vec3 direction, float maximum) : direction_(direction), maximum_(maximum) {}
    double violation(const NavigationMotionState& source,
                     const NavigationMotionStep& candidate,
                     float) const override {
        const double excess = std::max(
            0.,
            double(dot(candidate.state.transform.translation - source.transform.translation,
                       direction_))
                - double(maximum_));
        return excess * excess;
    }

private:
    Vec3 direction_;
    float maximum_;
};
inline void spatialConstraint(float scale, Vec3 direction) {
    constexpr float dt = 1.F / 64;
    NavigationMotionDriverSettings settings;
    settings.predictionSteps = 1;
    settings.sweeps = 1;
    NavigationMotionEnvironment environment;
    NavigationMotionState source;
    source.transform.translation = {scale, -2 * scale, 3 * scale};
    const auto before = source;
    const LinearConstraintModel model{scale};
    const StatelessMotionDriverRollout rollout{model};
    const MotionDriverTarget target{direction * scale, {1, 0, 0}, {}};
    const PlaneConstraint constraint{direction, .25F * scale * dt};
    const auto fit =
        driveMotionTarget(rollout, settings, environment, source, {}, target, dt, constraint);
    require(fit.admissible && constraint.violation(source, fit.result.motion, dt) == 0
                && dot(fit.result.motion.state.linearVelocity, direction) > 0
                && sameState(source, before),
            "spatial assessment composes with the same search without mutating its source");
}
template <class Rollout>
void constraintFailures(std::size_t& refused, std::size_t& malformed, std::size_t& exceptions) {
    NavigationMotionDriverSettings settings;
    settings.predictionSteps = 1;
    settings.sweeps = 1;
    NavigationMotionEnvironment environment;
    NavigationMotionState source;
    const MotionDriverTarget target{{1, 0, 0}, {1, 0, 0}, {}};
    for (double value : {1., std::numeric_limits<double>::infinity()}) {
        FaultModel model;
        const Rollout rollout{model};
        FailureConstraint constraint;
        constraint.value = value;
        const auto fit = driveMotionTarget(
            rollout, settings, environment, source, {}, target, 1.F / 64, constraint);
        require(!fit.admissible && model.calls == fit.result.modelSteps
                    && model.calls == 2 * constraint.calls && sameControl(fit.result.control, {})
                    && sameStep(fit.result.motion, {}),
                "refusal retains spent rollout work and never finalizes or fabricates a candidate");
        ++refused;
    }
    for (double value : {-1.,
                         -std::numeric_limits<double>::infinity(),
                         std::numeric_limits<double>::quiet_NaN()}) {
        FaultModel model;
        const Rollout rollout{model};
        FailureConstraint constraint;
        constraint.value = value;
        bool caught{};
        try {
            static_cast<void>(driveMotionTarget(
                rollout, settings, environment, source, {}, target, 1.F / 64, constraint));
        } catch (const std::runtime_error&) {
            caught = true;
        }
        require(caught && constraint.calls == 1 && model.calls == 2,
                "malformed assessment fails after its first actual forecast without retry");
        ++malformed;
    }
    for (std::size_t call : {1U, 3U, 7U}) {
        FaultModel model;
        const Rollout rollout{model};
        FailureConstraint constraint;
        constraint.throwAt = call; // Caller-owned query quota/failure, never a navigation default.
        bool caught{};
        try {
            static_cast<void>(driveMotionTarget(
                rollout, settings, environment, source, {}, target, 1.F / 64, constraint));
        } catch (const CallbackFailure&) {
            caught = true;
        }
        require(caught && constraint.calls == call && model.calls == 2 * call,
                "original assessment failure propagates once with cumulative consumed work");
        ++exceptions;
    }
}
template <class Rollout>
void hardGateCases(std::size_t& cases) {
    for (float scale : {.5F, 1.F, 2.F}) {
        NavigationMotionDriverSettings settings;
        settings.predictionSteps = settings.sweeps = 1;
        NavigationMotionEnvironment environment;
        NavigationMotionState source;
        source.linearVelocity = {scale, 0, 0};
        NavigationAgentProfile limits;
        limits.maximumSpeed = .5F * scale;
        const MotionDriverTarget target{{}, {1, 0, 0}, {}, &limits, {}};
        FaultModel model;
        const Rollout rollout{model};
        FailureConstraint additional;
        additional.throwAt = 1;
        const auto fit = driveMotionTarget(
            rollout, settings, environment, source, {}, target, 1.F / 64, additional);
        require(!fit.admissible && additional.calls == 0 && fit.result.modelSteps == model.calls
                    && model.calls > 0,
                "native dynamic refusal keeps work and precedes every additional policy query");
        ++cases;
    }
}
inline void hardGateContracts() {
    std::cout << "driver_constraint_hard_gate_begin\n";
    std::size_t cases{};
    hardGateCases<StatelessMotionDriverRollout>(cases);
    hardGateCases<IndependentRollout>(cases);
    require(cases == 6, "both rollout implementations preserve hard-gate ordering");
    std::cout << "driver_constraint_hard_gate native_refusals=" << cases
              << "\ndriver_constraint_hard_gate_end\n";
}
inline void constraintContracts() {
    std::cout << "driver_constraint_contract_begin\n";
    const SixDofMotionModel flight;
    const GroundVehicleMotionModel vehicle;
    std::size_t parity{}, spatial{}, refused{}, malformed{}, exceptions{};
    for (float scale : {.5F, 1.F, 2.F})
        for (float sign : {-1.F, 1.F}) {
            constraintParity(flight, scale, sign);
            constraintParity(vehicle, scale, sign);
            parity += 2;
            for (Vec3 axis : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}}) {
                spatialConstraint(scale, axis * sign);
                ++spatial;
            }
        }
    constraintFailures<StatelessMotionDriverRollout>(refused, malformed, exceptions);
    constraintFailures<IndependentRollout>(refused, malformed, exceptions);
    require(parity == 12 && spatial == 18 && refused == 4 && malformed == 6 && exceptions == 6,
            "all five constraint composition categories execute");
    std::cout << "driver_constraint_contract parity=" << parity << " spatial=" << spatial
              << " refused=" << refused << " malformed=" << malformed
              << " exceptions=" << exceptions << "\ndriver_constraint_contract_end\n";
    hardGateContracts();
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
    constraintContracts();
}
} // namespace rgn::test::rollout_contract
