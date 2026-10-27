#pragma once

#include <rgn/motion/control/movement_controller.h>

#include <algorithm>
#include <cmath>
#include <optional>

namespace rgn::motion_detail {
/// Borrowed user limits for an ordinary Cartesian response, not new settings.
struct TerminalResponseLimits {
    float speed;
    float acceleration;
    float jerk;
};

namespace terminal_response_detail {
/// First minimum-squared-jerk control for N>=3 semi-implicit steps ending at
/// (goal,0,0). With m=N-k+1, the terminal constraints on jerk are sum(j),
/// sum(m*j), sum(m*(m+1)*j/2). Projection onto those three polynomial rows
/// gives these coefficients; no continuous-time integration is substituted.
/// Preconditions: finite state/goal, positive h, finite integral N>=3.
inline Vec3 firstJerk(const MovementState& state, Vec3 goal, double n, double h) {
    const double inverse = 1. / n;
    const double duration = n * h;
    const double correction = (1. + inverse) * (1. + 2. * inverse);
    const double positionGain = ((60. / duration) / duration) / duration / correction;
    const double velocityGain = (12. * (3. - 4. * inverse) / duration) / duration / correction;
    const double accelerationGain =
        3. * (3. - 3. * inverse + 2. * inverse * inverse) / duration / correction;
    const auto component = [&](float p, float v, float a, float target) {
        return static_cast<float>(positionGain * (double(target) - double(p))
                                  - velocityGain * double(v) - accelerationGain * double(a));
    };
    return {component(state.position.x, state.velocity.x, state.acceleration.x, goal.x),
            component(state.position.y, state.velocity.y, state.acceleration.y, goal.y),
            component(state.position.z, state.velocity.z, state.acceleration.z, goal.z)};
}
inline Vec3 bounded(Vec3 value, float limit) {
    const double magnitude = std::hypot(double(value.x), double(value.y), double(value.z));
    return magnitude > double(limit) ? value * static_cast<float>(double(limit) / magnitude)
                                     : value;
}
} // namespace terminal_response_detail

/// Stateless proposal toward a producer-authorized final position at rest.
/// Recompute from the actual observation; never retain a speculative tail or
/// turn geometric arrival into an instantaneous physical stop. Host execution
/// and controller admission retain their existing ownership and certificates.
///
/// For the rest-to-rest N-step polynomial, N>=3, T=N*h, conservative norm bounds
/// are A<=12*d/T^2 and J<=60*d/T^3. These coefficients are not tunable weights:
/// acceleration uses
/// max|z(1-z)(1-2z)|=1/(6*sqrt(3)) and N>=3; jerk's extrema are the quadratic
/// endpoints (and the middle control at N=3). Choose duration from user A/J,
/// rounded upward to whole steps. Three scalar terminal conditions need N>=3.
/// Speed caps the next velocity preference instead of delaying the response:
/// a low desired speed must not preserve incoming lateral momentum for a very
/// long d/V horizon. The actual step still needs the common physical certificate.
///
/// Nonzero initial derivatives, rounding and receding the horizon do NOT inherit
/// a whole-plan certificate or optimality. Limit preferred jerk/acceleration and
/// velocity; speed clipping is not a proof of its resulting derivatives. Require
/// the ordinary actual-derivative, continuation, position
/// and swept-support certificates. Numerical inability returns no proposal.
/// O(1) arithmetic, auxiliary/retained storage; no allocation, callback, scan or
/// work proportional to N. N is a response time scale, not a prediction quota or
/// allocated rollout. Downstream certificate/oracle/reclamation costs excluded.
/// This repairs convergence; no runtime speedup or universal progress is claimed.
class TerminalResponse final {
public:
    [[nodiscard]] static std::optional<Vec3> propose(const MovementState& state,
                                                     Vec3 goal,
                                                     const TerminalResponseLimits& limits,
                                                     float step) {
        if (!state.position.finite() || !state.velocity.finite() || !state.acceleration.finite()
            || !goal.finite() || !std::isfinite(step) || step <= 0 || !std::isfinite(limits.speed)
            || limits.speed <= 0 || !std::isfinite(limits.acceleration) || limits.acceleration <= 0
            || !std::isfinite(limits.jerk) || limits.jerk <= 0)
            return std::nullopt;
        const double d = std::hypot(double(goal.x) - double(state.position.x),
                                    double(goal.y) - double(state.position.y),
                                    double(goal.z) - double(state.position.z));
        const double time = std::max(std::sqrt(12. * d / double(limits.acceleration)),
                                     std::cbrt(60. * d / double(limits.jerk)));
        const double n = std::max(3., std::ceil(time / double(step)));
        if (!std::isfinite(n) || !std::isfinite(n * double(step)))
            return std::nullopt;
        auto jerk = terminal_response_detail::firstJerk(state, goal, n, double(step));
        if (!jerk.finite())
            return std::nullopt;
        jerk = terminal_response_detail::bounded(jerk, limits.jerk);
        const auto acceleration = terminal_response_detail::bounded(
            state.acceleration + jerk * step, limits.acceleration);
        const auto velocity =
            terminal_response_detail::bounded(state.velocity + acceleration * step, limits.speed);
        return velocity.finite() ? std::optional{velocity} : std::nullopt;
    }
};
} // namespace rgn::motion_detail
