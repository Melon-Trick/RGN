#pragma once
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/velocity_servo.h>

#include <array>
#include <atomic>
#include <concepts>
#include <cstddef>
#include <stdexcept>
#include <variant>

#include "jolt_context.h"
#include "observation/cohort.h"
#include "observation/jolt.h"
#include "step_preparation.h"

// Jolt's prelude precedes narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/PhysicsStepListener.h>
#include <Jolt/Physics/PhysicsSystem.h>

namespace rgn::test_lab::physics_detail {
// Preserve the private prototype's synchronous runtime_error refusal contract.
// These are internal phase/physical precondition failures, never motion grants.
inline void requireCohortBranch(bool accepted, const char* message) {
    if (!accepted)
        throw std::runtime_error(message);
}
template <std::size_t N>
struct JoltCohortInputs {
    std::array<Vec3, N> desired;
    std::array<float, N> masses;
    float maximumAcceleration;
};
// Owned per-step observer/configuration. A caller supplies the immutable step
// interval explicitly; execution and callback verification use the same value.
// Bind while both observer and Context live; unregister before either dies.
// Callback facts only: O(1) own time/state, no body writes, locks, reentry or I/O;
// backend/atomic contention and reclamation remain separate costs.
class JoltCohortStepObserver final : public JPH::PhysicsStepListener {
public:
    explicit JoltCohortStepObserver(float interval) : interval_(interval) {}
    void bindTo(const JPH::PhysicsSystem& physics) noexcept {
        expected_ = &physics;
    }
    [[nodiscard]] float interval() const noexcept {
        return interval_;
    }
    [[nodiscard]] std::size_t calls() const noexcept {
        return calls_.load(std::memory_order_relaxed);
    }
    [[nodiscard]] bool valid() const noexcept {
        return !invalid_.load(std::memory_order_relaxed);
    }
    void OnStep(const JPH::PhysicsStepListenerContext& context) override {
        calls_.fetch_add(1, std::memory_order_relaxed);
        if (context.mPhysicsSystem != expected_ || context.mDeltaTime != interval_
            || !context.mIsFirstStep || !context.mIsLastStep)
            invalid_.store(true, std::memory_order_relaxed);
    }

private:
    const JPH::PhysicsSystem* expected_{};
    std::atomic_size_t calls_;
    std::atomic_bool invalid_;
    // The selected scalar uses the former observer's trailing alignment gap;
    // it is not a copied default or a second independent configuration value.
    const float interval_;
};

// Stateless Jolt actuation/observation adapter. Cardinality is an explicit type
// extent, not a scene identity or hidden agent cap. The composing host supplies
// controls, masses, acceleration and interval; no behavioral default is chosen.
template <std::size_t N>
struct JoltCohortDynamics {
    static_assert(N > 0);
    static constexpr std::size_t bodyCount = N;
    using Inputs = JoltCohortInputs<N>;
    using Ids = std::array<JPH::BodyID, N>;
    using Frame = PhysicsCohortFrame<N>;
    [[nodiscard]] static Frame observe(const JoltPhysicsContext& context, const Ids& ids) {
        return context.sceneFrame(ids);
    }
    [[nodiscard]] static bool sameFrame(const Frame& a, const Frame& b) {
        return samePhysicsCohortFrame(a, b);
    }
    [[nodiscard]] static PhysicsStepResult step(JoltPhysicsContext& context,
                                                const Inputs& input,
                                                const Ids& ids,
                                                float time,
                                                float interval) {
        const auto primary = context.actuationObservation();
        requireCohortBranch(primary.has_value(), "primary actuator observed before staging");
        const auto prepared = context.prepareStep(*primary, input.desired[0], time, interval);
        requireCohortBranch(std::holds_alternative<PreparedPhysicsStep>(prepared),
                            "primary command admitted before any staging");
        std::array<PreparedJoltBodyForce, N - 1> extras;
        for (std::size_t i = 1; i < N; ++i) {
            const auto observed = context.actuationObservation(
                JoltBodyObservationBinding{ids[i], input.masses[i], input.maximumAcceleration});
            requireCohortBranch(observed.has_value(), "extra actuator observed before staging");
            requireCohortBranch(observed->inverseMass == 1.F / input.masses[i],
                                "extra body has its requested physical mass");
            const auto servo = prepareVelocityServo(observed->velocity,
                                                    input.desired[i],
                                                    observed->linearDamping,
                                                    observed->maximumAcceleration,
                                                    observed->actuatorMass,
                                                    interval);
            requireCohortBranch(servo.prepared(), "same pure servo proposes the extra agent force");
            extras[i - 1] = {ids[i], servo.force, input.desired[i] != Vec3{}};
        }
        const auto receipt = context.applyStep(std::get<PreparedPhysicsStep>(prepared), extras);
        requireCohortBranch(
            receipt.succeeded() && receipt.observation.finite()
                && receipt.elapsedSeconds == static_cast<double>(interval),
            "production primary step advances all staged bodies once and returns actual facts");
        return receipt;
    }
};
// A dynamics substitution preserves ordered owned frame facts, complete joint
// preparation before writes, one real Context Update per step and actual receipt.
// Serialized calls; no hidden retry/source recapture, admission, storage or work
// credits. Refusal/throw may have physical effects only when step actually ran.
template <class Dynamics>
concept JoltCohortDynamicsContract = requires(JoltPhysicsContext& context,
                                              const JoltPhysicsContext& source,
                                              const typename Dynamics::Inputs& input,
                                              const typename Dynamics::Ids& ids,
                                              const typename Dynamics::Frame& frame,
                                              float time,
                                              float interval) {
    { Dynamics::bodyCount } -> std::convertible_to<std::size_t>;
    { Dynamics::observe(source, ids) } -> std::same_as<typename Dynamics::Frame>;
    { Dynamics::sameFrame(frame, frame) } -> std::same_as<bool>;
    { Dynamics::step(context, input, ids, time, interval) } -> std::same_as<PhysicsStepResult>;
};
static_assert(JoltCohortDynamicsContract<JoltCohortDynamics<1>>);
} // namespace rgn::test_lab::physics_detail
