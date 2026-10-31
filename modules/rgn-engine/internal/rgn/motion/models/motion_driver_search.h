#pragma once

#include <rgn/motion/models/navigation_motion_model.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <concepts>

namespace rgn::motion_detail {

// Assessment of one normalized control, not a live-body admission/certificate.
// Evaluators provide finite cost, nonnegative violation (infinity allowed), and
// admissible == (violation == 0). The owner validates source/settings/objective.
struct MotionControlScore {
    double cost;
    bool admissible;
    double violation;
};
struct MotionControlSelection {
    NavigationMotionControl control;
    MotionControlScore score;
};

template <class Evaluation>
concept MotionControlEvaluator =
    requires(Evaluation& evaluate, const NavigationMotionControl& control) {
        { evaluate(control) } -> std::same_as<MotionControlScore>;
    };

// Existing deterministic normalized-control search, statically composed with a
// synchronous evaluator. It retains no evaluator/source, callback or ledger.
// Precondition: valid previous control and caller-validated sweeps. The evaluator
// owns prediction, objective/feasibility and cumulative credits. Calls preserve
// order and original exceptions; no cache, retry, renewal or refund is introduced.
// The result is only the best sampled assessment. Positive violation is not a
// proof of global infeasibility; the owner must refuse it, and re-evaluate the
// selected immediate motion before any separate support/admission/publication.
//
// D=7 structural actuator fields, R=5 existing refinement radii, B=12 backtracks,
// S=caller sweeps. Unconstrained: at most 2+9*D*S evaluator calls. Constrained:
// at most 2+B+D*S*(R*(4+3*B)+9*(1+B)) calls, conservatively including all optional
// interpolations/backtracks. O(S*D*(R+1)*(B+1)) evaluator invocations;
// O(S*D*D*(R+1)*(B+1)) worst-case orchestration includes D-field interpolation
// and effort passes. Shared read-only stencil O(D+R), call-local/returned value
// O(D), no retained dynamic allocation. D/R/B are fixed here, hence O(S).
// Evaluator integration/query/locking/allocation/reclamation and diagnostic costs
// remain excluded and owned by composition. No asymptotic/CPU gain is claimed.
namespace control_search_detail {
// One call-local numerical search state. The owner below exposes only a value
// result; evaluator references cannot escape through the selection boundary.
template <MotionControlEvaluator Evaluation>
class ControlSearch final {
public:
    ControlSearch(Evaluation& evaluator, NavigationMotionControl previous, bool constrained)
        : evaluator_(evaluator), constrained_(constrained), best_(previous),
          score_(evaluator(previous)) {}
    [[nodiscard]] MotionControlSelection run(int sweeps) {
        accept({}, evaluator_({}));
        for (int sweep = 0; sweep < sweeps; ++sweep)
            for (const auto field : fields) {
                if (constrained_ && score_.violation > 0)
                    refineFeasibility(field);
                probeAxis(field);
            }
        return {best_, MotionControlScore{score_.cost, score_.violation == 0, score_.violation}};
    }

private:
    static constexpr std::array fields{&NavigationMotionControl::throttle,
                                       &NavigationMotionControl::brake,
                                       &NavigationMotionControl::steering,
                                       &NavigationMotionControl::pitch,
                                       &NavigationMotionControl::yaw,
                                       &NavigationMotionControl::roll,
                                       &NavigationMotionControl::lift};
    // Existing deterministic numerical stencil: five decimal local radii,
    // 1/16 interpolation probe, twelve halvings and positive-curvature floor.
    // Preserve the algorithm's sample/order/credit contract, not host settings.
    // +/-1 clamps are the normalized actuator domain; 1/2 and 2 are algebra.
    static constexpr std::array feasibilityRadii{.02F, .002F, .0002F, .00002F, .000002F};
    static constexpr float interpolationProbe = .0625F;
    static constexpr int maximumBacktracks = 12;
    static constexpr double curvatureFloor = 1.e-12;
    // Constrained equal-cost controls prefer less actuation: a held brake
    // can hide throttle at rest. Standalone ties retain their original control.
    static double effort(const NavigationMotionControl& control) {
        double squared{};
        for (const auto field : fields)
            squared += double(control.*field) * double(control.*field);
        return squared;
    }
    void accept(NavigationMotionControl candidate, MotionControlScore candidateScore) {
        if (constrained_ && score_.violation == 0 && !candidateScore.admissible
            && candidateScore.cost < score_.cost) {
            const auto requested = candidate;
            float fraction = 1.F;
            for (int refinement = 0; refinement < maximumBacktracks && !candidateScore.admissible;
                 ++refinement) {
                fraction *= .5F;
                for (const auto field : fields)
                    candidate.*field = best_.*field + (requested.*field - best_.*field) * fraction;
                candidateScore = evaluator_(candidate);
            }
        }
        if ((score_.violation > 0 && candidateScore.violation < score_.violation)
            || (candidateScore.admissible
                && (candidateScore.cost < score_.cost
                    || (constrained_ && candidateScore.cost == score_.cost
                        && effort(candidate) < effort(best_))))) {
            best_ = candidate;
            score_ = candidateScore;
        }
    }
    void refineFeasibility(float NavigationMotionControl::* field) {
        for (float radius : feasibilityRadii) {
            const auto local = best_;
            auto left = local, right = local;
            left.*field = std::max(-1.F, local.*field - radius);
            right.*field = std::min(1.F, local.*field + radius);
            const auto lhs = evaluator_(left), rhs = evaluator_(right), mid = evaluator_(local);
            accept(left, lhs);
            accept(right, rhs);
            const double curvature = lhs.violation + rhs.violation - 2 * mid.violation;
            // Refusal may be +infinity. Such values are comparable for selection,
            // but do not define a parabola; inf/inf would produce a NaN actuator.
            // Keep the already assessed probes and their work, skip only this
            // invalid interpolation. O(1) time/storage guard; no callback, budget
            // increase or retry. Search bounds/finite-case order stay unchanged.
            if (std::isfinite(curvature) && curvature > 0 && left.*field == local.*field - radius
                && right.*field == local.*field + radius) {
                auto optimum = local;
                optimum.*field = std::clamp(
                    local.*field
                        + float(.5 * double(radius) * (lhs.violation - rhs.violation) / curvature),
                    -1.F,
                    1.F);
                accept(optimum, evaluator_(optimum));
            }
        }
    }
    void probeAxis(float NavigationMotionControl::* field) {
        const auto centre = best_;
        const bool feasibility = score_.violation > 0;
        const auto merit = [&](MotionControlScore evaluation) {
            return feasibility ? evaluation.violation : evaluation.cost;
        };
        auto zero = centre;
        zero.*field = 0;
        const auto zeroCost = evaluator_(zero);
        accept(zero, zeroCost);
        // Fit each sign separately: built-ins deliberately ignore negative throttle/brake.
        // A single parabola across that actuator dead zone can wrongly choose no movement.
        for (float sign : {-1.F, 1.F}) {
            constexpr float probe = interpolationProbe;
            auto middle = centre, edge = centre, saturated = centre;
            middle.*field = sign * probe * .5F;
            edge.*field = sign * probe;
            saturated.*field = sign;
            accept(saturated, evaluator_(saturated));
            const auto middleCost = evaluator_(middle), edgeCost = evaluator_(edge);
            accept(middle, middleCost);
            accept(edge, edgeCost);
            const double a = 2 * (merit(edgeCost) - 2 * merit(middleCost) + merit(zeroCost));
            const double b = merit(edgeCost) - merit(zeroCost) - a;
            // Even finite assessments can overflow these coefficients. Require
            // a finite parabola before division; otherwise retain sampled facts.
            // O(1) scalar work/storage, no integration/query/allocation or refund.
            // This is domain validity, not an objective or feasibility tolerance.
            if (std::isfinite(a) && std::isfinite(b) && a > curvatureFloor) {
                auto candidate = centre;
                candidate.*field = sign
                                   * static_cast<float>(std::clamp(
                                       static_cast<double>(probe) * -b / (2 * a), 0., 1.));
                accept(candidate, evaluator_(candidate));
            }
        }
    }
    Evaluation& evaluator_;
    const bool constrained_;
    NavigationMotionControl best_;
    MotionControlScore score_;
};
} // namespace control_search_detail

template <MotionControlEvaluator Evaluation>
[[nodiscard]] MotionControlSelection selectMotionControl(Evaluation& score,
                                                         NavigationMotionControl previous,
                                                         int sweeps,
                                                         bool constrained) {
    return control_search_detail::ControlSearch<Evaluation>{score, previous, constrained}.run(
        sweeps);
}
} // namespace rgn::motion_detail
