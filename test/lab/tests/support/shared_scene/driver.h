#pragma once

#include <rgn/engine/session/execution/service_update.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "../../../src/physics/velocity_control_map.h"
#include "../world_inputs_contract.h"
#include "capture.h"

namespace rgn::test_lab::test::shared_scene {
// One member's actuator view over a joint closed scene. All other controls are
// fixed candidate values for this fit, not frozen physical bodies: every replay
// integrates the entire original scene with contacts. No source/body authority.
// Motion owns fitting, objective, limits and work; the cohort later admits ALL
// responses again, because fitting a neighbour may change this member's result.
// This fixture supports one immediate-period horizon, explicitly configured by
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
class JointSceneDriverRollout final : public motion_detail::IMotionDriverRollout {
public:
    JointSceneDriverRollout(CapturedScene& scene,
                            std::array<Vec3, bodyCount> desired,
                            const VelocityControlMap& map,
                            const engine_detail::ServiceCohortIntent& intent,
                            std::size_t body,
                            Vec3 anchorOffset)
        : scene_(scene), desired_(desired), map_(map), intent_(intent), body_(body),
          anchorOffset_(anchorOffset) {}
    [[nodiscard]] bool valid() const noexcept override {
        return scene_.fittingAvailable() && map_.valid() && body_ < bodyCount
               && anchorOffset_.finite();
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
        requireInputs(
            valid() && input.deltaTime == interval && input.settings.predictionSteps == 1
                && input.settings.horizon == interval
                && input.state.transform == intent_.observed.motion.state.transform
                && input.state.linearVelocity == intent_.observed.motion.state.linearVelocity
                && input.state.angularVelocity == intent_.observed.motion.state.angularVelocity
                && input.state.engineSpeedRadians
                       == intent_.observed.motion.state.engineSpeedRadians
                && input.state.gear == intent_.observed.motion.state.gear
                && input.environment.gravity == intent_.settings.environment.gravity,
            "joint rollout uses the configured source and one real immediate period");
        auto desired = desired_;
        desired[body_] = map_.request(control);
        const std::array key{std::bit_cast<std::uint32_t>(desired[body_].x),
                             std::bit_cast<std::uint32_t>(desired[body_].y),
                             std::bit_cast<std::uint32_t>(desired[body_].z)};
        if (lastRequest_ != key) {
            ++work; // Factual joint integration attempt, retained even if restore/step refuses.
            frame = scene_.evaluate(desired);
            ++evaluations;
            lastRequest_ = key;
        } else {
            ++reused;
        }
        auto next = intent_.observed.motion;
        next.state.transform.translation = frame.positions[body_] - anchorOffset_;
        next.state.linearVelocity = frame.velocities[body_];
        next.linearAcceleration =
            (next.state.linearVelocity - input.state.linearVelocity) / interval;
        return next;
    }
    mutable CapturedFrame frame;
    mutable std::size_t evaluations{};
    mutable std::size_t reused{};

private:
    CapturedScene& scene_;
    std::array<Vec3, bodyCount> desired_;
    const VelocityControlMap& map_;
    const engine_detail::ServiceCohortIntent& intent_;
    std::size_t body_;
    Vec3 anchorOffset_;
    mutable std::optional<std::array<std::uint32_t, 3>> lastRequest_;
};
} // namespace rgn::test_lab::test::shared_scene
