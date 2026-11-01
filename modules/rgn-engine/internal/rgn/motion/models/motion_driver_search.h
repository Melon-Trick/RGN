#pragma once

#include <rgn/motion/models/navigation_motion_model.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <optional>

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
// original exceptions; no cache, retry, renewal or refund is introduced.
// Original successful traces remain unchanged; finite failed fits also sample
// coupled feasibility before returning a refusal.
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
// O(D), plus O(D^2) call-local quadratic scratch on finite failed fits.
// Coupled restoration adds O(R*D^2) queries/O(R*D^3) scalar work, still within
// the above fixed-D conservative query bound (see implementation proof).
// Failed fits also cover the outer domain and build one bounded-domain model:
// <=56+43+336 further calls for D=7, still within that bound; O(D^3) scalar work
// and O(D^2) stack, with no retained dynamic allocation.
// Failed fits finally propose controls from the objective using the same local
// stencil: <=2+D*S*(4R+9) further evaluations, O(S*D^2*(R+1)) scalar work/O(D)
// stack. Combined finite failed S=1 prefix <=1025, below the existing bound2233.
// No retained dynamic allocation. D/R/B are fixed here, hence O(S).
// Evaluator integration/query/locking/allocation/reclamation and diagnostic costs
// remain excluded and owned by composition. No asymptotic/CPU gain is claimed.
namespace control_search_detail {
inline constexpr std::array fields{&NavigationMotionControl::throttle,
                                   &NavigationMotionControl::brake,
                                   &NavigationMotionControl::steering,
                                   &NavigationMotionControl::pitch,
                                   &NavigationMotionControl::yaw,
                                   &NavigationMotionControl::roll,
                                   &NavigationMotionControl::lift};

// Local finite-difference quadratic of violation only. This value owns no
// provider, actuator authority or certification. A stationary point is merely
// a proposal: the original evaluator must independently accept it.
struct ControlQuadraticModel {
    static constexpr auto dimensions = fields.size();
    using Vector = std::array<double, dimensions>;
    using Matrix = std::array<Vector, dimensions>;
    Matrix hessian{};
    Vector gradient{};
    Vector offsets{};
    Vector values{};

    bool diagonal(std::size_t i,
                  double base,
                  double first,
                  double second,
                  double firstOffset,
                  double secondOffset) {
        if (!std::isfinite(first) || !std::isfinite(second) || firstOffset == 0 || secondOffset == 0
            || firstOffset == secondOffset)
            return false;
        const double firstSlope = (first - base) / firstOffset;
        const double secondSlope = (second - base) / secondOffset;
        const double quadratic = (secondSlope - firstSlope) / (secondOffset - firstOffset);
        hessian[i][i] = 2 * quadratic;
        gradient[i] = firstSlope - quadratic * firstOffset;
        offsets[i] = firstOffset;
        values[i] = first;
        return std::isfinite(hessian[i][i]) && std::isfinite(gradient[i]);
    }
    bool mixed(std::size_t i, std::size_t j, double base, double pair) {
        // Group differences so a mathematically inactive field stays exactly zero.
        const double curvature =
            ((pair - values[j]) - (values[i] - base)) / (offsets[i] * offsets[j]);
        hessian[i][j] = hessian[j][i] = curvature;
        return std::isfinite(curvature);
    }
    std::optional<double> coordinateStep(std::size_t index) const {
        if (hessian[index][index] <= 0)
            return std::nullopt;
        const double step = -gradient[index] / hessian[index][index];
        return std::isfinite(step) ? std::optional<double>{step} : std::nullopt;
    }
    void exchange(std::size_t first, std::size_t second) {
        std::swap(hessian[first], hessian[second]);
        for (auto& row : hessian)
            std::swap(row[first], row[second]);
        std::swap(gradient[first], gradient[second]);
    }
    bool eliminate(std::size_t pivot) {
        for (std::size_t i = pivot + 1; i < dimensions; ++i) {
            const double factor = hessian[i][pivot] / hessian[pivot][pivot];
            gradient[i] -= factor * gradient[pivot];
            if (!std::isfinite(gradient[i]))
                return false;
            for (std::size_t j = pivot + 1; j < dimensions; ++j) {
                hessian[i][j] -= factor * hessian[pivot][j];
                if (!std::isfinite(hessian[i][j]))
                    return false;
            }
            hessian[i][pivot] = 0;
        }
        return true;
    }
    bool nullRemainder(std::size_t rank) const {
        for (std::size_t i = rank; i < dimensions; ++i) {
            if (gradient[i] != 0)
                return false;
            for (std::size_t j = rank; j < dimensions; ++j)
                if (hessian[i][j] != 0)
                    return false;
        }
        return true;
    }
    // Symmetric diagonal pivoting, exact inactive directions frozen. Indefinite,
    // unresolved null or non-finite systems decline: no regularization can
    // silently change the owning feasibility metric. Rounding may decline a
    // valid local model; that is a missed proposal, never an admission.
    std::optional<Vector> stationaryPoint() {
        std::array<std::size_t, dimensions> order{};
        for (std::size_t i = 0; i < dimensions; ++i)
            order[i] = i;
        std::size_t rank{};
        for (; rank < dimensions; ++rank) {
            auto pivot = rank;
            for (auto i = rank + 1; i < dimensions; ++i)
                if (hessian[i][i] > hessian[pivot][pivot])
                    pivot = i;
            if (hessian[pivot][pivot] <= 0) {
                if (!nullRemainder(rank))
                    return std::nullopt;
                break;
            }
            exchange(rank, pivot);
            std::swap(order[rank], order[pivot]);
            if (!eliminate(rank))
                return std::nullopt;
        }
        if (rank == 0)
            return std::nullopt;
        Vector step{}, result{};
        for (auto i = rank; i-- > 0;) {
            double rhs = -gradient[i];
            for (auto j = i + 1; j < rank; ++j)
                rhs -= hessian[i][j] * step[j];
            step[i] = rhs / hessian[i][i];
            if (!std::isfinite(step[i]))
                return std::nullopt;
            result[order[i]] = step[i];
        }
        return result;
    }
};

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
                    refineMetric(field, [](MotionControlScore value) { return value.violation; });
                probeAxis(field);
            }
        if (constrained_ && score_.violation > 0 && std::isfinite(score_.violation)) {
            restoreCoupledFeasibility();
            if (score_.violation > 0)
                probeOuterDomain();
            if (score_.violation > 0)
                restoreDomainFeasibility();
            if (score_.violation > 0)
                probeCoupledDomain();
        }
        if (constrained_ && score_.violation > 0)
            proposeObjective(sweeps);
        return {best_, MotionControlScore{score_.cost, score_.violation == 0, score_.violation}};
    }
    // Advisory objective domain only. The supplied evaluator owns this metric;
    // it does not expose a physical selection or admission to its caller.
    // Precondition: its objective projection admits every normalized input.
    void runObjective(int sweeps) {
        accept({}, evaluator_({}));
        for (int sweep = 0; sweep < sweeps; ++sweep)
            for (const auto field : fields) {
                refineMetric(field, [](MotionControlScore value) { return value.cost; });
                probeAxis(field);
            }
    }

private:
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
    template <class Metric>
    void refineMetric(float NavigationMotionControl::* field, Metric measure) {
        for (float radius : feasibilityRadii) {
            const auto local = best_;
            auto left = local, right = local;
            left.*field = std::max(-1.F, local.*field - radius);
            right.*field = std::min(1.F, local.*field + radius);
            const auto lhs = evaluator_(left), rhs = evaluator_(right), mid = evaluator_(local);
            accept(left, lhs);
            accept(right, rhs);
            const double curvature = measure(lhs) + measure(rhs) - 2 * measure(mid);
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
                        + float(.5 * double(radius) * (measure(lhs) - measure(rhs)) / curvature),
                    -1.F,
                    1.F);
                accept(optimum, evaluator_(optimum));
            }
        }
    }

    void proposeObjective(int sweeps) {
        // Flat/infinite feasibility scores can hide an isolated admissible
        // island even when the finite objective describes useful nearby controls.
        // Reuse the original local stencil with objective merit, after ALL
        // earlier phases failed. Every actual query still uses the original
        // evaluator and credits. Only its real assessments enter this selection;
        // the inner cost-only assessment cannot authorize a body/publication.
        // After a feasible sample, skip unsafe accepts instead of backtracking:
        // this keeps <=2+DS*(4R+9) calls (205 for S=1), O(SD^2(R+1)) scalar
        // work/O(D) stack, no own allocation/retained state. Provider, callback,
        // integration/allocation/reclamation costs excluded; no CPU gain claimed.
        // Refused S=1 total <=820+205=1025 <2233 existing reservation. Exceptions
        // propagate and work is never refunded. No new tolerance/radius or grant.
        // Evidence/limits: test/benchmarks/reports/control-objective-20261101.
        auto objective = [&](const NavigationMotionControl& control) {
            const auto actual = evaluator_(control);
            if (score_.violation > 0 || actual.admissible)
                accept(control, actual);
            return MotionControlScore{actual.cost, true, 0};
        };
        ControlSearch<decltype(objective)>{objective, best_, false}.runObjective(sweeps);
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

    bool sampleDiagonals(ControlQuadraticModel& model,
                         const NavigationMotionControl& centre,
                         double base,
                         float radius) {
        for (std::size_t i = 0; i < fields.size(); ++i) {
            const auto field = fields[i];
            const float step = centre.*field > 0 ? -radius : radius;
            auto first = centre, second = centre;
            first.*field += step;
            second.*field += 2 * step;
            const auto one = evaluator_(first);
            accept(first, one);
            if (score_.violation == 0)
                return false;
            const auto two = evaluator_(second);
            accept(second, two);
            if (score_.violation == 0
                || !model.diagonal(i,
                                   base,
                                   one.violation,
                                   two.violation,
                                   double(first.*field) - double(centre.*field),
                                   double(second.*field) - double(centre.*field)))
                return false;
        }
        return true;
    }
    bool
    sampleMixed(ControlQuadraticModel& model, const NavigationMotionControl& centre, double base) {
        for (std::size_t i = 0; i < fields.size(); ++i)
            for (auto j = i + 1; j < fields.size(); ++j) {
                auto pair = centre;
                pair.*fields[i] = float(double(centre.*fields[i]) + model.offsets[i]);
                pair.*fields[j] = float(double(centre.*fields[j]) + model.offsets[j]);
                const auto result = evaluator_(pair);
                accept(pair, result);
                if (score_.violation == 0 || !model.mixed(i, j, base, result.violation))
                    return false;
            }
        return true;
    }
    void restoreCoupledFeasibility() {
        // Run only after the original search has failed with a finite merit.
        // Existing successful selections/callback traces remain unchanged. A
        // quadratic includes mixed derivatives lost by coordinate minimization;
        // an opaque/nonquadratic provider need not admit its stationary proposal.
        // Original hard checks, exceptions and cumulative caller credits apply.
        // No objective/feasibility tolerance, regularizer or extra sweep exists.
        // For D actuators and R existing radii, at most R*(2D+D(D-1)/2+1)
        // additional evaluations (180 for D=7,R=5), O(R*D^3) scalar work and
        // O(D^2) stack, no allocation/retained memory. Provider costs excluded.
        // A failed coordinate prefix has no feasible best, hence no backtracks:
        // <=2+DS*(4R+9). With S>=1, the combined bound remains below the
        // pre-existing conservative constrained bound documented above.
        for (const auto radius : feasibilityRadii) {
            if (score_.violation == 0)
                break;
            const auto centre = best_;
            const double base = score_.violation;
            ControlQuadraticModel model;
            if (!sampleDiagonals(model, centre, base, radius) || !sampleMixed(model, centre, base))
                continue;
            const auto step = model.stationaryPoint();
            if (!step)
                continue;
            auto candidate = centre;
            for (std::size_t i = 0; i < fields.size(); ++i)
                candidate.*fields[i] =
                    float(std::clamp(double(centre.*fields[i]) + (*step)[i], -1., 1.));
            accept(candidate, evaluator_(candidate));
        }
    }

    // Shared closed-form polling stencil, one or two distinct owned axes.
    // The centre is frozen during this subspace; no score ties move it.
    // N axes, L existing dyadic levels: <=L*2^N evaluator calls, O(L*2^N*D)
    // scalar copying and O(D) stack, excluding provider/callback costs.
    template <std::size_t N>
    void probeDomain(const std::array<std::size_t, N>& axes) {
        static_assert(N >= 1 && N <= 2);
        const auto centre = best_;
        for (int level = 0;; ++level) {
            const float span = std::ldexp(1.F, -level);
            if (span <= interpolationProbe)
                break;
            for (std::size_t signs = 0; signs < (std::size_t{1} << N); ++signs) {
                auto candidate = centre;
                for (std::size_t i = 0; i < N; ++i)
                    candidate.*fields[axes[i]] =
                        (signs & (std::size_t{1} << i)) != 0 ? span : -span;
                accept(candidate, evaluator_(candidate));
                if (score_.violation == 0)
                    return;
            }
        }
    }
    void probeOuterDomain() {
        // Cover the existing gap from the local interpolation probe to the
        // structural normalized endpoint. Binary subdivision reuses the same
        // half-step algebra; there is no new distance/weight/quality setting.
        // This is candidate preparation after finite failed fits, not a host
        // retry or an additional configured objective sweep. Every sampled
        // point still needs the original hard assessment. Earlier successful
        // fits never reach this phase; exceptions/credits are not intercepted.
        // L=ceil(log2(1/interpolationProbe))=4, D=7: <=2DL=56 evaluations,
        // O(LD^2) scalar copies/O(D) stack, no own allocation/retained memory.
        // Provider/callback/allocation/reclamation costs excluded. Including
        // the domain quadratic, S=1 remains <=205+180+56+43=484 <2233.
        // No global completeness or CPU gain follows from this finite stencil.
        for (std::size_t i = 0; i < fields.size(); ++i) {
            probeDomain(std::array{i});
            if (score_.violation == 0)
                return;
        }
    }
    void probeCoupledDomain() {
        // A coordinate-flat response may require simultaneous axis changes;
        // neither local curvature nor axis-only outer probes prove infeasibility.
        // Reuse the same stencil on each signed two-axis diagonal, only after
        // ALL earlier phases refused. Their successful traces stay exact.
        // No quality threshold, sweep, retry, refund or model admission added.
        // D fields, L existing levels: <=4L*D(D-1)/2 calls (336 for D=7,L=4),
        // O(L*D^3) scalar copying/O(D) stack, no allocation or retained state.
        // Callback/integration/allocation/reclamation costs remain excluded.
        // Complete failed S=1 fit <=205+180+56+43+336=820 <2233 existing bound;
        // every actual query spends original cumulative credits. This finite
        // diagonal stencil does not prove global feasibility or completeness.
        // Evidence/limitations: test/benchmarks/reports/control-face-20261031.
        for (std::size_t i = 0; i < fields.size(); ++i)
            for (auto j = i + 1; j < fields.size(); ++j) {
                probeDomain(std::array{i, j});
                if (score_.violation == 0)
                    return;
            }
    }
    bool sampleDomainDiagonals(ControlQuadraticModel& model,
                               const NavigationMotionControl& centre,
                               double base) {
        for (std::size_t i = 0; i < fields.size(); ++i) {
            const auto field = fields[i];
            auto left = centre, right = centre;
            // Normalized box endpoints; a centre already on that face uses
            // the box midpoint so both offsets remain distinct and nonzero.
            left.*field = centre.*field == -1.F ? 0.F : -1.F;
            right.*field = centre.*field == 1.F ? 0.F : 1.F;
            const auto lhs = evaluator_(left);
            accept(left, lhs);
            if (score_.violation == 0)
                return false;
            const auto rhs = evaluator_(right);
            accept(right, rhs);
            if (score_.violation == 0
                || !model.diagonal(i,
                                   base,
                                   lhs.violation,
                                   rhs.violation,
                                   double(left.*field) - double(centre.*field),
                                   double(right.*field) - double(centre.*field)))
                return false;
            const auto step = model.coordinateStep(i);
            if (!step)
                continue;
            auto candidate = centre;
            candidate.*field = float(std::clamp(double(centre.*field) + *step, -1., 1.));
            accept(candidate, evaluator_(candidate));
            if (score_.violation == 0)
                return false;
        }
        return true;
    }
    void restoreDomainFeasibility() {
        // A later actuator can change an earlier actuator's active response.
        // Local radii then model only one piece of a hybrid/clamped response.
        // Use the STRUCTURAL normalized domain for one additional quadratic,
        // after all original successful fits have already returned unchanged.
        // Its coordinate/stationary points are proposals, checked by the same
        // evaluator/source and final immediate gate. No extra configured sweep,
        // tolerance, relaxation, credit refund or host retry is introduced.
        // D fields: <=3D+D(D-1)/2+1 evaluations (43 for D=7), O(D^3)
        // scalar work/O(D^2) stack, no allocation/retained state. Provider,
        // callback/allocation/reclamation costs remain excluded. Entirely
        // refused prefixes never backtrack; including outer probes, S=1 still uses
        // <=205+180+56+43=484,
        // below the existing conservative constrained bound2233. Every actual
        // integration consumes its original cumulative ledger. No CPU gain
        // or global feasibility claim; opaque/nonquadratic models may decline.
        // Evidence/limits: test/benchmarks/reports/control-poll-20261031.
        const auto centre = best_;
        const double base = score_.violation;
        ControlQuadraticModel model;
        if (!sampleDomainDiagonals(model, centre, base) || !sampleMixed(model, centre, base))
            return;
        const auto step = model.stationaryPoint();
        if (!step)
            return;
        auto candidate = centre;
        for (std::size_t i = 0; i < fields.size(); ++i)
            candidate.*fields[i] =
                float(std::clamp(double(centre.*fields[i]) + (*step)[i], -1., 1.));
        accept(candidate, evaluator_(candidate));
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
