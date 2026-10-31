#pragma once

#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/motion_model_validation.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>

#include "context.h"

namespace rgn::test_lab::physics_detail {

// Pure caller-owned linear map of the seven normalized driver actuators, in
// their declared order. Required coefficients: no hidden speeds/defaults or
// vehicle/brake semantics. Zero coefficients explicitly disable an actuator.
struct VelocityControlMap {
    std::array<Vec3, 7> coefficients;
    [[nodiscard]] bool valid() const noexcept {
        for (const auto value : coefficients)
            if (!value.finite())
                return false;
        return true;
    }
    [[nodiscard]] Vec3 request(const NavigationMotionControl& control) const noexcept {
        const std::array values{control.throttle,
                                control.brake,
                                control.steering,
                                control.pitch,
                                control.yaw,
                                control.roll,
                                control.lift};
        Vec3 result;
        for (std::size_t i = 0; i < values.size(); ++i)
            result += coefficients[i] * values[i];
        return result;
    }
};

// Preserve branch admission and the complete original physics failure receipt.
// This exception never authorizes retry/publication or refunds attempted work.
class PhysicsRolloutError final : public std::runtime_error {
public:
    PhysicsRolloutError(PhysicsBranchFailure failure, std::optional<PhysicsStepResult> actual)
        : std::runtime_error("physical driver rollout refused"), cause(failure), receipt(actual) {}
    PhysicsBranchFailure cause;
    std::optional<PhysicsStepResult> receipt;
};

template <class Branch>
concept LinearPhysicsBranch = PhysicsBranchReplay<Branch> && requires(const Branch& branch) {
    { branch.linearSource() } -> std::same_as<std::optional<PhysicsLinearBranchSource>>;
};

// Private synchronous driver adapter. Borrow one already captured/admitted
// branch and parent operation ledger; both outlive this noncopyable adapter.
// No live World borrow, body authority, model callback or persistent allocation.
// Caller supplies the finite world-space body-center minus navigation-anchor
// offset. Translation changes frame only;velocities and raw failure receipts
// retain their physical meaning. No hidden origin/radius/height default.
// All evaluations start from the same closed observation/time, not a preceding
// candidate. The caller must revalidate its live source before any publication.
// Only identity-oriented translation servo capability is accepted; engine,
// angular/traction/rollover state is absent, not synthesized from contact counts.
// Environment gravity must match the capture; surface/fluid metadata is unused:
// actual materials/contacts/medium behavior belongs to the captured backend.
// For P horizon steps, P+1 integration attempts and two restarts; final immediate
// uses one integration and one restart. O(P) orchestration/O(1) local memory,
// excluding restore/step/locking/backend allocation and callback/reclamation costs.
// Exception diagnostics retain their separate allocation costs.
// Caller-supplied map has seven structural coefficients, O(1) arithmetic/storage.
template <LinearPhysicsBranch Branch>
class PhysicsMotionDriverRollout final : public motion_detail::IMotionDriverRollout {
public:
    PhysicsMotionDriverRollout(Branch& branch, VelocityControlMap control, Vec3 anchorOffset)
        : branch_(branch), control_(control), source_(branch.linearSource()),
          anchorOffset_(anchorOffset) {
        if (!source_)
            throw PhysicsRolloutError{PhysicsBranchFailure::unsupportedSource, std::nullopt};
        if (!control_.valid() || !anchorOffset_.finite())
            throw std::invalid_argument("non-finite physical actuator map");
        state_.transform.translation = source_->observation.position - anchorOffset_;
        state_.linearVelocity = source_->observation.velocity;
    }
    PhysicsMotionDriverRollout(const PhysicsMotionDriverRollout&) = delete;
    PhysicsMotionDriverRollout& operator=(const PhysicsMotionDriverRollout&) = delete;
    PhysicsMotionDriverRollout(PhysicsMotionDriverRollout&&) = delete;
    PhysicsMotionDriverRollout& operator=(PhysicsMotionDriverRollout&&) = delete;
    ~PhysicsMotionDriverRollout() override = default;
    [[nodiscard]] bool valid() const noexcept override {
        return state_.valid() && source_->gravity.finite()
               && std::isfinite(source_->simulationTime);
    }
    [[nodiscard]] const NavigationMotionState& sourceState() const noexcept {
        return state_;
    }
    [[nodiscard]] float sourceTime() const noexcept {
        return source_->simulationTime;
    }
    [[nodiscard]] motion_detail::MotionDriverPrediction
    evaluate(const motion_detail::MotionDriverRolloutInput& input,
             const NavigationMotionControl& control,
             std::size_t& work) const override {
        validate(input, control);
        auto horizon = predict(control,
                               input.settings.horizon / float(input.settings.predictionSteps),
                               static_cast<std::size_t>(input.settings.predictionSteps),
                               work);
        return {horizon.state, immediate(input, control, work)};
    }
    [[nodiscard]] NavigationMotionStep
    immediate(const motion_detail::MotionDriverRolloutInput& input,
              const NavigationMotionControl& control,
              std::size_t& work) const override {
        validate(input, control);
        return predict(control, input.deltaTime, 1, work);
    }

private:
    void validate(const motion_detail::MotionDriverRolloutInput& input,
                  const NavigationMotionControl& control) const {
        const auto& state = input.state;
        if (!input.settings.valid() || !valid()
            || !motion_detail::validMotionRequest(
                state, control, input.environment, input.deltaTime)
            || state.transform != state_.transform || state.linearVelocity != state_.linearVelocity
            || state.angularVelocity != Vec3{} || state.engineSpeedRadians != 0 || state.gear != 0
            || input.environment.gravity != source_->gravity)
            throw std::invalid_argument("physical driver input differs from its closed source");
    }
    [[nodiscard]] NavigationMotionStep predict(const NavigationMotionControl& control,
                                               float interval,
                                               std::size_t count,
                                               std::size_t& work) const {
        const auto desired = control_.request(control);
        if (!desired.finite())
            throw std::invalid_argument("unrepresentable physical actuator request");
        NavigationMotionStep last;
        auto previous = state_.linearVelocity;
        std::optional<PhysicsStepResult> actual;
        const auto replay = replayPhysicsBranch(
            branch_,
            count,
            interval,
            [&](std::size_t) {
                if (work == std::numeric_limits<std::size_t>::max())
                    throw std::overflow_error("driver integration count exhausted");
                ++work;
                return desired;
            },
            [&](std::size_t, const PhysicsStepResult& receipt) {
                actual = receipt;
                if (!receipt.succeeded())
                    return;
                last.state = state_;
                last.state.transform.translation = receipt.observation.position - anchorOffset_;
                last.state.linearVelocity = receipt.observation.velocity;
                last.linearAcceleration = (last.state.linearVelocity - previous) / interval;
                previous = last.state.linearVelocity;
                motion_detail::requireValidMotionStep(last);
            });
        if (!replay.succeeded)
            throw PhysicsRolloutError{replay.failure, actual};
        return last;
    }
    Branch& branch_;
    const VelocityControlMap control_;
    const std::optional<PhysicsLinearBranchSource> source_;
    const Vec3 anchorOffset_;
    NavigationMotionState state_;
};
} // namespace rgn::test_lab::physics_detail
