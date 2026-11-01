#pragma once

#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/motion_model_validation.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>

#include <cmath>
#include <concepts>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>

#include "context.h"
#include "velocity_control_map.h"
#include "velocity_servo_proposal.h"

namespace rgn::test_lab::physics_detail {

template <class Branch>
concept LinearPhysicsBranch = PhysicsBranchReplay<Branch> && requires(const Branch& branch) {
    { branch.linearSource() } -> std::same_as<std::optional<PhysicsLinearBranchSource>>;
};

// Pure translation-capability conversion shared by rollout and already
// certified sequence responses. Source is one closed identity-oriented linear
// body capture; the explicit finite offset changes only its reference frame.
// No integration, contact inference, live-source validation or work debit.
// All input/output values are owned facts, never an application permission.
// Each helper uses O(1) own arithmetic/value storage and no allocation;
// validity checks and exception diagnostics retain their separate costs.
[[nodiscard]] inline NavigationMotionState
linearMotionState(const PhysicsLinearBranchSource& source, Vec3 anchorOffset) {
    NavigationMotionState state;
    state.transform.translation = source.observation.position - anchorOffset;
    state.linearVelocity = source.observation.velocity;
    return state;
}
[[nodiscard]] inline bool validLinearMotionSource(const PhysicsLinearBranchSource& source,
                                                  const NavigationMotionState& state) noexcept {
    return state.valid() && source.gravity.finite() && std::isfinite(source.simulationTime);
}
inline void validateLinearMotionRequest(const PhysicsLinearBranchSource& source,
                                        const NavigationMotionState& expected,
                                        const motion_detail::MotionDriverRolloutInput& input,
                                        const NavigationMotionControl& control) {
    const auto& state = input.state;
    if (!input.settings.valid() || !validLinearMotionSource(source, expected)
        || !motion_detail::validMotionRequest(state, control, input.environment, input.deltaTime)
        || state.transform != expected.transform || state.linearVelocity != expected.linearVelocity
        || state.angularVelocity != Vec3{} || state.engineSpeedRadians != 0 || state.gear != 0
        || input.environment.gravity != source.gravity)
        throw std::invalid_argument("physical driver input differs from its closed source");
}
// Caller supplies a successful receipt of this SAME linear source, the actual
// preceding velocity and positive finite interval, already admitted by replay.
// This conversion does not certify provenance/support or integrate again.
[[nodiscard]] inline NavigationMotionStep linearMotionResponse(const NavigationMotionState& source,
                                                               Vec3 anchorOffset,
                                                               const PhysicsStepResult& receipt,
                                                               Vec3 previous,
                                                               float interval) {
    NavigationMotionStep response;
    response.state = source;
    response.state.transform.translation = receipt.observation.position - anchorOffset;
    response.state.linearVelocity = receipt.observation.velocity;
    response.linearAcceleration = (response.state.linearVelocity - previous) / interval;
    motion_detail::requireValidMotionStep(response);
    return response;
}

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
        state_ = linearMotionState(*source_, anchorOffset_);
    }
    PhysicsMotionDriverRollout(const PhysicsMotionDriverRollout&) = delete;
    PhysicsMotionDriverRollout& operator=(const PhysicsMotionDriverRollout&) = delete;
    PhysicsMotionDriverRollout(PhysicsMotionDriverRollout&&) = delete;
    PhysicsMotionDriverRollout& operator=(PhysicsMotionDriverRollout&&) = delete;
    ~PhysicsMotionDriverRollout() override = default;
    [[nodiscard]] bool valid() const noexcept override {
        return validLinearMotionSource(*source_, state_);
    }
    [[nodiscard]] const NavigationMotionState& sourceState() const noexcept {
        return state_;
    }
    [[nodiscard]] float sourceTime() const noexcept {
        return source_->simulationTime;
    }
    [[nodiscard]] motion_detail::MotionDriverControlProposal
    proposeControl(const motion_detail::MotionDriverRolloutInput& input) const override {
        // The zero value is used only for the common request/source validation;
        // no prediction or actuation is performed by this calculation boundary.
        validate(input, {});
        if (!source_->actuator)
            return {motion_detail::MotionDriverProposalStatus::unsupported, {}};
        const auto request = proposeServoSourceVelocity(*source_->actuator, input.deltaTime);
        const auto control = request ? control_.controlFor(*request) : std::nullopt;
        return control ? motion_detail::
                             MotionDriverControlProposal{motion_detail::MotionDriverProposalStatus::
                                                             available,
                                                         *control}
                       : motion_detail::MotionDriverControlProposal{
                             motion_detail::MotionDriverProposalStatus::unavailable, {}};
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
        validateLinearMotionRequest(*source_, state_, input, control);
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
                last = linearMotionResponse(state_, anchorOffset_, receipt, previous, interval);
                previous = last.state.linearVelocity;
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
