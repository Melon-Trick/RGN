#pragma once
#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <array>
#include <bit>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>

#include "observation/cohort.h"
#include "velocity_control_map.h"
namespace rgn::test_lab::physics_detail {
// Caller-owned immutable motion facts through this one synchronous fit. This is
// not a retained MotionDriverRolloutInput, body borrow or application grant.
// The branch/map/source/other controls outlive the adapter and stay immutable,
// except this adapter's own evaluate calls. No external replay/apply or reentry.
struct CohortMotionDriverSource {
    const NavigationMotionStep& motion;
    const Vec3 gravity;
    const float interval;
};
template <class Branch, std::size_t N>
concept CohortDriverBranch =
    requires(Branch& branch, const Branch& source, std::array<Vec3, N> desired) {
        { source.fittingAvailable() } noexcept -> std::same_as<bool>;
        { branch.evaluate(desired) } -> std::same_as<PhysicsCohortFrame<N>>;
    };
// One member's actuator view over a joint closed scene. All other controls are
// fixed candidate values for this fit, not frozen physical bodies: every replay
// integrates the entire original scene with contacts. No source/body authority.
// Motion owns fitting, objective, limits and work; the cohort later admits ALL
// responses again, because fitting a neighbour may change this member's result.
// This adapter supports one immediate-period horizon, explicitly configured by
// composition. No longer horizon is approximated or silently substituted.
// Exact same-root calculation reuse, not another fitting/search strategy:
// with P=1 and horizon=dt the horizon and immediate request are identical.
// Consecutive normalized controls can also decode to the same binary32 request
// (unused actuator fields included). Retain only the last successful result;
// its 3 component bit patterns include signed zero. Source, other controls,
// map, gravity and dt are immutable for this one fit. No approximate key, live
// source, user callback, exception or cross-frame result is cached.
// For Q immediate calls/U<=Q consecutive distinct requests, D=3 axes/B bodies:
// O(Q*D) validation/key arithmetic, U restores and real solver Updates, O(D) key
// plus the existing O(B*D) frame/stack. No allocation or persistent cache. Source
// copying/solver, Native search/callbacks, locks/allocation/reclamation keep
// separate costs. Only actual integration attempts increment model work; no
// spent credits are refunded. Selected commands/observations are unchanged.
// Measurement: service-joint-driver-20261102; no CPU gain is assumed.
template <std::size_t N, class Branch>
    requires CohortDriverBranch<Branch, N>
class PhysicsCohortMotionDriverRollout final : public motion_detail::IMotionDriverRollout {
public:
    PhysicsCohortMotionDriverRollout(Branch& scene,
                                     std::array<Vec3, N> desired,
                                     const VelocityControlMap& map,
                                     const CohortMotionDriverSource& source,
                                     std::size_t body,
                                     Vec3 anchorOffset)
        : scene_(scene), desired_(desired), map_(map), source_(source), body_(body),
          anchorOffset_(anchorOffset) {}
    PhysicsCohortMotionDriverRollout(const PhysicsCohortMotionDriverRollout&) = delete;
    PhysicsCohortMotionDriverRollout& operator=(const PhysicsCohortMotionDriverRollout&) = delete;
    PhysicsCohortMotionDriverRollout(PhysicsCohortMotionDriverRollout&&) = delete;
    PhysicsCohortMotionDriverRollout& operator=(PhysicsCohortMotionDriverRollout&&) = delete;
    ~PhysicsCohortMotionDriverRollout() override = default;
    [[nodiscard]] bool valid() const noexcept override {
        return scene_.fittingAvailable() && map_.valid() && body_ < N && anchorOffset_.finite()
               && source_.motion.state.valid() && source_.gravity.finite()
               && std::isfinite(source_.interval) && source_.interval > 0;
    }
    [[nodiscard]] motion_detail::MotionDriverPrediction
    evaluate(const motion_detail::MotionDriverRolloutInput& input,
             const NavigationMotionControl& control,
             std::size_t& work) const override {
        const auto next = immediate(input, control, work);
        return {next.state, next};
    }
    [[nodiscard]] NavigationMotionStep
    immediate(const motion_detail::MotionDriverRolloutInput& input,
              const NavigationMotionControl& control,
              std::size_t& work) const override {
        if (!(valid() && input.deltaTime == source_.interval && input.settings.predictionSteps == 1
              && input.settings.horizon == source_.interval
              && input.state.transform == source_.motion.state.transform
              && input.state.linearVelocity == source_.motion.state.linearVelocity
              && input.state.angularVelocity == source_.motion.state.angularVelocity
              && input.state.engineSpeedRadians == source_.motion.state.engineSpeedRadians
              && input.state.gear == source_.motion.state.gear
              && input.environment.gravity == source_.gravity))
            throw std::runtime_error(
                "joint rollout uses the configured source and one real immediate period");
        auto desired = desired_;
        desired[body_] = map_.request(control);
        const std::array key{std::bit_cast<std::uint32_t>(desired[body_].x),
                             std::bit_cast<std::uint32_t>(desired[body_].y),
                             std::bit_cast<std::uint32_t>(desired[body_].z)};
        if (lastRequest_ != key) {
            if (work == std::numeric_limits<std::size_t>::max())
                throw std::overflow_error("driver integration count exhausted");
            ++work; // Factual attempt retained even when restore/integration refuses.
            frame_ = scene_.evaluate(desired);
            ++evaluations_;
            lastRequest_ = key;
        } else
            ++reused_;
        auto next = source_.motion;
        next.state.transform.translation = frame_.positions[body_] - anchorOffset_;
        next.state.linearVelocity = frame_.velocities[body_];
        next.linearAcceleration =
            (next.state.linearVelocity - input.state.linearVelocity) / source_.interval;
        return next;
    }
    [[nodiscard]] const PhysicsCohortFrame<N>& lastFrame() const {
        if (!valid() || !lastRequest_)
            throw std::runtime_error("no successful current cohort driver prediction");
        return frame_;
    }
    [[nodiscard]] std::size_t evaluationCount() const noexcept {
        return evaluations_;
    }
    [[nodiscard]] std::size_t reuseCount() const noexcept {
        return reused_;
    }

private:
    mutable PhysicsCohortFrame<N> frame_;
    mutable std::size_t evaluations_{};
    mutable std::size_t reused_{};
    Branch& scene_;
    std::array<Vec3, N> desired_;
    const VelocityControlMap& map_;
    const CohortMotionDriverSource& source_;
    std::size_t body_;
    Vec3 anchorOffset_;
    mutable std::optional<std::array<std::uint32_t, 3>> lastRequest_;
};
} // namespace rgn::test_lab::physics_detail
