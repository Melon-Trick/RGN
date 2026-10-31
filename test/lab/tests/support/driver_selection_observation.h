#pragma once

#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>

namespace rgn::test_lab::test::ground {

// Test-only observer of the actual driver calls, not another search or replay.
// The Ground consumer supplies the same immutable limits/observed acceleration
// as its native target. Borrow the rollout/profile for this synchronous attempt;
// no live World, controller mutation, extra integration or stored call history.
// Forward every request/work reference once, preserving order and exceptions.
// Metrics use the native dynamic-limit contract and O(1) retained/auxiliary
// storage; their arithmetic/diagnostic I/O is not included in integration credits.
class DriverSelectionObservation final : public motion_detail::IMotionDriverRollout {
public:
    DriverSelectionObservation(const motion_detail::IMotionDriverRollout& source,
                               const NavigationAgentProfile& limits,
                               Vec3 observedAcceleration)
        : source_(source), limits_(limits), acceleration_(observedAcceleration) {}
    [[nodiscard]] bool valid() const noexcept override {
        return source_.valid();
    }
    [[nodiscard]] motion_detail::MotionDriverPrediction
    evaluate(const motion_detail::MotionDriverRolloutInput& input,
             const NavigationMotionControl& control,
             std::size_t& work) const override {
        ++evaluations_;
        auto prediction = source_.evaluate(input, control, work);
        const double violation =
            motion_detail::drivenVelocityViolation(limits_,
                                                   input.state.linearVelocity,
                                                   acceleration_,
                                                   prediction.immediate.state.linearVelocity,
                                                   input.deltaTime);
        if (evaluations_ == 1) {
            firstViolation_ = violation;
            firstVelocity_ = prediction.immediate.state.linearVelocity;
        }
        minimumViolation_ = std::min(minimumViolation_, violation);
        if (violation == 0)
            ++feasible_;
        return prediction;
    }
    [[nodiscard]] NavigationMotionStep
    immediate(const motion_detail::MotionDriverRolloutInput& input,
              const NavigationMotionControl& control,
              std::size_t& work) const override {
        ++finalizations_;
        return source_.immediate(input, control, work);
    }
    void report() const {
        std::cout << std::setprecision(std::numeric_limits<double>::max_digits10)
                  << "driver_selection evaluations=" << evaluations_
                  << " finalizations=" << finalizations_ << " feasible=" << feasible_
                  << " first_violation=" << firstViolation_
                  << " minimum_violation=" << minimumViolation_
                  << " first_velocity=" << firstVelocity_.x << ',' << firstVelocity_.y << ','
                  << firstVelocity_.z << '\n';
    }

private:
    const motion_detail::IMotionDriverRollout& source_;
    const NavigationAgentProfile& limits_;
    const Vec3 acceleration_;
    mutable std::size_t evaluations_{}, finalizations_{}, feasible_{};
    mutable double firstViolation_{std::numeric_limits<double>::infinity()};
    mutable double minimumViolation_{std::numeric_limits<double>::infinity()};
    mutable Vec3 firstVelocity_{};
};
} // namespace rgn::test_lab::test::ground
