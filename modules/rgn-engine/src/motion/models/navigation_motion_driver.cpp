#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/motion_driver_search.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/motion/models/motion_model_validation.h>
#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>

namespace rgn {
bool NavigationMotionDriverSettings::valid() const noexcept {
    return std::isfinite(horizon) && horizon >= .01F && horizon <= 2.F && predictionSteps >= 1
           && predictionSteps <= 16 && sweeps >= 1 && sweeps <= 4
           && std::isfinite(orientationWeight) && orientationWeight >= 0
           && std::isfinite(angularVelocityWeight) && angularVelocityWeight >= 0;
}
namespace {
using namespace motion_detail;
// Existing native policy, now composed explicitly behind the same assessment
// port as host-owned constraints. It borrows the target for this one fit.
class TargetMotionConstraint final : public IMotionDriverConstraint {
public:
    explicit TargetMotionConstraint(const MotionDriverTarget& target) : target_(target) {}
    double violation(const NavigationMotionState& source,
                     const NavigationMotionStep& candidate,
                     float deltaTime) const override {
        return target_.limits ? drivenVelocityViolation(*target_.limits,
                                                        source.linearVelocity,
                                                        target_.observedAcceleration,
                                                        candidate.state.linearVelocity,
                                                        deltaTime)
                              : 0;
    }

private:
    const MotionDriverTarget& target_;
};
double checkedViolation(double value) {
    if (std::isnan(value) || value < 0)
        throw std::runtime_error("invalid motion candidate constraint violation");
    return value;
}
// Native dynamics are a necessary gate. A refused sample retains its original
// violation for feasibility refinement; no further policy can authorize it.
// Extra constraints see only native-admissible candidates. This shares the hard
// assessment rather than making each feature recompute it, preserving sampled
// decisions for the equivalent conditional support policy. Spent model work is
// retained; skipping an unneeded query is not a credit refund or retry.
// E evaluated controls/F<=E native-admissible samples: O(E) scalar orchestration,
// F additional queries, O(1) stack/retained values, no own allocation. Provider,
// callback, integration, locking/allocation/reclamation costs remain separate.
// Constant-factor query/arithmetic reduction, not an asymptotic improvement.
// Measurements/limits: test/benchmarks/reports/driven-support-selection-20261031.
class AdditionalMotionConstraint final : public IMotionDriverConstraint {
public:
    AdditionalMotionConstraint(const MotionDriverTarget& target,
                               const IMotionDriverConstraint& additional)
        : native_(target), additional_(additional) {}
    double violation(const NavigationMotionState& source,
                     const NavigationMotionStep& candidate,
                     float deltaTime) const override {
        const double native = checkedViolation(native_.violation(source, candidate, deltaTime));
        if (native > 0)
            return native;
        const double additional =
            checkedViolation(additional_.violation(source, candidate, deltaTime));
        return std::max(native, additional);
    }

private:
    TargetMotionConstraint native_;
    const IMotionDriverConstraint& additional_;
};
double motionTargetCost(const NavigationMotionDriverSettings& settings,
                        const MotionDriverTarget& target,
                        const MotionDriverPrediction& prediction) {
    const float scale = std::max(1.F, target.velocity.lengthSquared());
    const auto& predicted = prediction.horizon;
    const auto& immediate = prediction.immediate;
    // The controller command is for this tick. Predicting its velocity over the whole
    // horizon would erase small jerk-limited commands and repeatedly stall at rest.
    // A soft horizon objective starts releasing acceleration before the speed cap.
    // Held controls are not a feasibility certificate: the next tick refits them.
    const double horizonExcess = target.limits ? std::max(0.,
                                                          double(predicted.linearVelocity.length())
                                                              - double(target.limits->maximumSpeed))
                                               : 0;
    const double cost =
        horizonExcess * horizonExcess / double(scale)
        + static_cast<double>((immediate.state.linearVelocity - target.velocity).lengthSquared()
                              / scale)
        + settings.orientationWeight
              * static_cast<double>((predicted.transform.forward - target.forward).lengthSquared())
        + settings.angularVelocityWeight
              * static_cast<double>(
                  (predicted.angularVelocity - target.angularVelocity).lengthSquared());
    if (!std::isfinite(cost))
        throw std::runtime_error("non-finite motion prediction");
    return cost;
}
// The evaluator/rollout protocol is unchanged. Static composition of the
// final native policy permits devirtualization; an explicitly supplied abstract
// constraint retains its dispatch contract. Fit retains O(1) own values and no
// policy/rollout reference in its result. S sweeps and D controls keep the search
// bound documented in motion_driver_search.h; policy/model queries, callbacks,
// allocation and reclamation retain their costs. No CPU/asymptotic gain claimed.
template <class Constraint>
MotionDriverFit fitMotionTarget(const IMotionDriverRollout& rollout,
                                const NavigationMotionDriverSettings& settings,
                                const NavigationMotionEnvironment& environment,
                                const NavigationMotionState& state,
                                NavigationMotionControl previous,
                                const MotionDriverTarget& target,
                                float deltaTime,
                                const Constraint& constraint,
                                bool constrained) {
    if (!settings.valid() || !rollout.valid() || !target.velocity.finite()
        || !target.forward.finite() || !target.angularVelocity.finite()
        || !motion_detail::validMotionRequest(state, previous, environment, deltaTime))
        throw std::invalid_argument("invalid motion driver request");
    NavigationMotionDriverResult result;
    const MotionDriverRolloutInput input{settings, environment, state, deltaTime};
    const auto score = [&](const NavigationMotionControl& control) {
        const auto prediction = rollout.evaluate(input, control, result.modelSteps);
        const double cost = motionTargetCost(settings, target, prediction);
        const double violation =
            checkedViolation(constraint.violation(state, prediction.immediate, deltaTime));
        return MotionControlScore{cost, violation == 0, violation};
    };
    auto selection = selectMotionControl(score, previous, settings.sweeps, constrained);
    // Preserve every originally accepted fit. A provider may know a source-
    // consistent inverse that a finite black-box stencil misses; its single
    // offer is assessed by the SAME objective/native/additional gates. It never
    // authorizes a body. At most one pure proposal callback and one extra
    // evaluate; the existing final immediate remains independently requested.
    // O(1) own values/work beyond the existing search, no allocation or retry;
    // provider arithmetic, integrations, callbacks and reclamation keep their
    // declared costs and original cumulative ledger. No sweep/limit raised.
    if (constrained && !selection.score.admissible) {
        const auto proposal = rollout.proposeControl(input);
        if (proposal.status != MotionDriverProposalStatus::unsupported
            && proposal.status != MotionDriverProposalStatus::unavailable
            && proposal.status != MotionDriverProposalStatus::available)
            throw std::invalid_argument("unknown motion driver proposal status");
        if (proposal.status == MotionDriverProposalStatus::available) {
            if (!proposal.control.valid())
                throw std::invalid_argument("invalid normalized motion driver proposal");
            const auto assessment = score(proposal.control);
            if (assessment.admissible)
                selection = {proposal.control, assessment};
        }
    }
    if (!std::isfinite(selection.score.cost) || selection.score.violation > 0)
        return {result, false};
    result.control = selection.control;
    result.motion = rollout.immediate(input, selection.control, result.modelSteps);
    return {result, true};
}
} // namespace
motion_detail::MotionDriverFit
motion_detail::driveMotionTarget(const IMotionDriverRollout& rollout,
                                 const NavigationMotionDriverSettings& settings,
                                 const NavigationMotionEnvironment& environment,
                                 const NavigationMotionState& state,
                                 NavigationMotionControl previous,
                                 const MotionDriverTarget& target,
                                 float deltaTime) {
    return fitMotionTarget(rollout,
                           settings,
                           environment,
                           state,
                           previous,
                           target,
                           deltaTime,
                           TargetMotionConstraint{target},
                           target.limits != nullptr);
}
motion_detail::MotionDriverFit
motion_detail::driveMotionTarget(const IMotionDriverRollout& rollout,
                                 const NavigationMotionDriverSettings& settings,
                                 const NavigationMotionEnvironment& environment,
                                 const NavigationMotionState& state,
                                 NavigationMotionControl previous,
                                 const MotionDriverTarget& target,
                                 float deltaTime,
                                 const IMotionDriverConstraint& constraint) {
    return fitMotionTarget(rollout,
                           settings,
                           environment,
                           state,
                           previous,
                           target,
                           deltaTime,
                           AdditionalMotionConstraint{target, constraint},
                           true);
}
bool motion_detail::StatelessMotionDriverRollout::valid() const noexcept {
    return model_.valid();
}
NavigationMotionStep
motion_detail::StatelessMotionDriverRollout::advance(const NavigationMotionState& state,
                                                     const NavigationMotionControl& control,
                                                     const NavigationMotionEnvironment& environment,
                                                     float deltaTime,
                                                     std::size_t& work) const {
    ++work;
    auto step = model_.step(state, control, environment, deltaTime);
    motion_detail::requireValidMotionStep(step);
    return step;
}
motion_detail::MotionDriverPrediction
motion_detail::StatelessMotionDriverRollout::evaluate(const MotionDriverRolloutInput& input,
                                                      const NavigationMotionControl& control,
                                                      std::size_t& work) const {
    auto predicted = input.state;
    const float dt = input.settings.horizon / static_cast<float>(input.settings.predictionSteps);
    for (int i = 0; i < input.settings.predictionSteps; ++i)
        predicted = advance(predicted, control, input.environment, dt, work).state;
    // The immediate branch starts from the source, never the horizon endpoint.
    // Preserve the model call/validation order of the original driver.
    return {predicted, immediate(input, control, work)};
}
NavigationMotionStep
motion_detail::StatelessMotionDriverRollout::immediate(const MotionDriverRolloutInput& input,
                                                       const NavigationMotionControl& control,
                                                       std::size_t& work) const {
    return advance(input.state, control, input.environment, input.deltaTime, work);
}
motion_detail::MotionDriverFit
motion_detail::driveMotionTarget(const INavigationMotionModel& model,
                                 const NavigationMotionDriverSettings& settings,
                                 const NavigationMotionEnvironment& environment,
                                 const NavigationMotionState& state,
                                 NavigationMotionControl previous,
                                 const MotionDriverTarget& target,
                                 float deltaTime) {
    const StatelessMotionDriverRollout rollout{model};
    return driveMotionTarget(rollout, settings, environment, state, previous, target, deltaTime);
}
NavigationMotionDriverResult driveMotionModel(const INavigationMotionModel& model,
                                              const NavigationMotionDriverSettings& settings,
                                              const NavigationMotionEnvironment& environment,
                                              const NavigationMotionState& state,
                                              NavigationMotionControl previous,
                                              Vec3 desiredVelocity,
                                              float deltaTime) {
    const auto forward = desiredVelocity.lengthSquared() > .01F ? desiredVelocity.normalized()
                                                                : state.transform.forward;
    return motion_detail::driveMotionTarget(model,
                                            settings,
                                            environment,
                                            state,
                                            previous,
                                            {desiredVelocity, forward, {}},
                                            deltaTime)
        .result;
}
} // namespace rgn
