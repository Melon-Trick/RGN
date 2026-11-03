#pragma once

#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/execution/service_update.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/preparation/driven_response.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/volume/volume.h>

#include <array>
#include <cstddef>
#include <iostream>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <variant>

#include "../../../src/physics/application.h"
#include "../../../src/physics/context.h"
#include "../../../src/physics/jolt_context.h"
#include "../../../src/physics/velocity_control_map.h"
#include "../jolt_context_access.h"
#include "../world_inputs_contract.h"
#include "capture.h"
#include "native.h"

// Jolt's prelude precedes narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Physics/Body/BodyID.h>

namespace rgn::test_lab::test::shared_scene {
struct ServiceBody {
    JointResponse response;
    std::size_t calls{};
};
// Fixture composition of the same closed physical source, not a model per
// member. Its original host controls preserve the historical response; the
// single prediction now occurs only after every native intent is available.
struct JointSceneResponse {
    CapturedScene& capture;
    const JoltPhysicsContext& live;
    const std::array<JPH::BodyID, bodyCount>& ids;
    const CapturedFrame& initial;
    const std::array<Vec3, bodyCount>& previous;
    const JourneyInputs& input;
    const VelocityControlMap& map;
    Vec3 gravity;
    std::array<ServiceBody, bodyCount>& bodies;
    int category;
    float scale;
    CapturedFrame predicted;
    bool prepared{};
    void prepare() {
        requireInputs(!prepared, "joint physical prediction belongs to one complete preparation");
        prepared = true;
        predicted = capture.predict();
        requireInputs(sameCapturedFrame(capturedFrame(live, ids), initial),
                      "joint prediction leaves the live physical scene unchanged");
        for (std::size_t i = 0; i < bodyCount; ++i)
            bodies[i].response.next =
                jointResponse(initial, predicted, previous, input, map, gravity, i).next;
        if (category == 1)
            bodies.back().response.next.motion.state.linearVelocity = {3 * scale, 0, 0};
    }
};
class JointScenePreparation final : public engine_detail::IServiceCohortPreparation {
public:
    JointScenePreparation(JointSceneResponse& source,
                          const std::array<std::size_t, bodyCount>& order)
        : source_(source), order_(order) {}
    std::size_t calls{};
    int failure{};
    bool prepare(std::span<const engine_detail::ServiceCohortIntent> intents,
                 float dt,
                 std::span<engine_detail::ServiceCohortResponse> responses) override {
        ++calls;
        requireInputs(intents.size() == bodyCount && responses.size() == bodyCount
                          && dt == interval,
                      "one collective preparation sees every original native intent");
        for (const auto& intent : intents)
            requireInputs(intent.movement.valid,
                          "all native geometric intents exist before the joint response");
        if (failure == 1)
            return false;
        if (failure == 2)
            throw std::runtime_error("joint preparation failed");
        source_.prepare();
        for (std::size_t i = 0; i < bodyCount; ++i) {
            auto& body = source_.bodies[order_[i]];
            requireInputs(body.calls++ == 0, "joint response written once per member");
            responses[i] = {body.response(intents[i].settings, intents[i].observed, dt), 1};
        }
        return true;
    }

private:
    JointSceneResponse& source_;
    const std::array<std::size_t, bodyCount>& order_;
};
class ServiceHost final : public engine_detail::IServiceCohortAdmission {
public:
    ServiceHost(CapturedScene& captured, JoltPhysicsContext& source, float instant, int selected)
        : capture(captured), context(source), time(instant), category(selected) {}
    CapturedScene& capture;
    JoltPhysicsContext& context;
    float time;
    int category;
    std::size_t calls{}, publications{};
    std::optional<PhysicsApplicationResult<PhysicsStepResult>> result;
    void admit(engine_detail::IServiceCohortPublication& publication) override {
        ++calls;
        if (category == 3)
            requireInputs(context.allowSleeping(true),
                          "late physical source invalidation retains the native group");
        result = capture.applySource(context,
                                     time,
                                     category == 4 ? PhysicsApplicationPermission::denied
                                                   : PhysicsApplicationPermission::permitted,
                                     [&]() noexcept {
                                         if (category == 2)
                                             return false;
                                         const bool committed = publication.publish();
                                         publications += committed ? 1U : 0U;
                                         return committed;
                                     });
    }
};
inline bool sameStatus(const NavigationServiceOutput& a, const NavigationServiceOutput& b) {
    return a.agent == b.agent && a.request == b.request && a.state == b.state
           && a.pathStatus == b.pathStatus && a.destination == b.destination
           && a.segmentIndex == b.segmentIndex && a.segmentCount == b.segmentCount
           && a.replanRequired == b.replanRequired && a.progress.status == b.progress.status
           && a.progress.secondsWithoutProgress == b.progress.secondsWithoutProgress
           && a.progress.referenceRemainingDistance == b.progress.referenceRemainingDistance
           && a.progress.pathPointIndex == b.progress.pathPointIndex;
}
inline void
acknowledgeShared(NavigationService& service,
                  std::array<engine_detail::ServiceMovementCompletion, bodyCount>& completions,
                  const std::array<ServiceBody, bodyCount>& bodies,
                  const CapturedFrame& actual,
                  const CapturedFrame& initial) {
    std::array<NavigationDrivenState, bodyCount> observed;
    for (std::size_t i = 0; i < bodyCount; ++i) {
        observed[i] = bodies[i].response.next;
        observed[i].motion.state.transform.translation = actual.positions[i];
        observed[i].motion.state.linearVelocity = actual.velocities[i];
        observed[i].observedAcceleration =
            (actual.velocities[i] - initial.velocities[i]) / interval;
    }
    const std::array claims{
        engine_detail::ServiceMovementCompletionClaim{completions[0], observed[0]},
        engine_detail::ServiceMovementCompletionClaim{completions[1], observed[1]},
        engine_detail::ServiceMovementCompletionClaim{completions[2], observed[2]}};
    std::array<engine_detail::ServiceMovementAcknowledgement, bodyCount> output;
    const auto result = engine_detail::ServiceUpdate::acknowledgeAll(service, claims, output);
    const bool settled = initial.velocities[0] == Vec3{} && actual.velocities[0] == Vec3{}
                         && observed[0].observedAcceleration == Vec3{};
    requireInputs(result.status == engine_detail::ServiceCompletionBatchStatus::memberRefused
                      && result.claimed && result.member == 0
                      && result.cause
                             == (settled ? engine_detail::ServiceCompletionStatus::incompleteRoute
                                         : engine_detail::ServiceCompletionStatus::unsettled),
                  "actual shared application is not a logical destination or a parking promise");
    for (const auto& receipt : completions)
        requireInputs(
            !receipt,
            "collective acknowledgement consumes every claimed publication without retry");
}
inline void checkServiceResult(const engine_detail::ServiceCohortResult& result,
                               const ServiceHost& host,
                               int category,
                               std::size_t rejectedMember) {
    const bool applied = category == 0;
    requireInputs(result.status
                      == (applied         ? engine_detail::ServiceCohortStatus::published
                          : category == 1 ? engine_detail::ServiceCohortStatus::memberRefused
                                          : engine_detail::ServiceCohortStatus::admissionRefused),
                  "whole Service preparation/publication retains the original stage refusal");
    requireInputs(host.publications == (applied ? 1U : 0U)
                      && host.calls == (category == 1 ? 0U : 1U),
                  "only one fully prepared group reaches host admission and publication");
    if (category == 1)
        requireInputs(result.member == rejectedMember
                          && result.driven == NavigationDrivenStatus::commandRejected,
                      "last body refusal retains index and native cause");
    const auto* refusal =
        host.result ? std::get_if<PhysicsApplicationRefusal>(&*host.result) : nullptr;
    const auto* sourceFailure =
        host.result ? std::get_if<PhysicsBranchFailure>(&*host.result) : nullptr;
    if (category == 2)
        requireInputs(refusal && *refusal == PhysicsApplicationRefusal::publicationRefused,
                      "publication refusal cannot advance physics");
    if (category == 3)
        requireInputs(sourceFailure && *sourceFailure == PhysicsBranchFailure::staleSource,
                      "original source refusal crosses the Service host boundary unchanged");
    if (category == 4)
        requireInputs(refusal && *refusal == PhysicsApplicationRefusal::permissionDenied,
                      "original permission refusal crosses the Service host boundary unchanged");
}
inline void
preflightService(NavigationService& service,
                 const std::array<engine_detail::ServiceCohortInput, bodyCount>& requests,
                 std::array<NavigationServiceOutput, bodyCount>& outputs,
                 JointScenePreparation& preparation,
                 ServiceHost& host,
                 int category) {
    using engine_detail::ServiceCohortInput;
    using engine_detail::ServiceCohortStatus;
    std::array invalid{requests[0], requests[1], requests[2]};
    if (category == 1)
        invalid[1].agent = invalid[0].agent;
    // Reference-bearing inputs cannot be assigned to alias a different receipt.
    const std::array alias{
        requests[0],
        ServiceCohortInput{
            requests[1].agent, requests[1].settings, requests[1].observed, requests[0].completion},
        requests[2]};
    const std::span<const ServiceCohortInput> selected =
        category == 0   ? std::span<const ServiceCohortInput>{}
        : category == 2 ? std::span<const ServiceCohortInput>{alias}
                        : std::span<const ServiceCohortInput>{invalid};
    const auto result = engine_detail::ServiceUpdate::updateAll(
        service,
        selected,
        category == 3 ? 0.0F : interval,
        std::span{outputs}.first(category == 4 ? bodyCount - 1 : bodyCount),
        preparation,
        host);
    requireInputs(result.status
                          == (category == 1 ? ServiceCohortStatus::duplicateAgent
                                            : ServiceCohortStatus::invalidRequest)
                      && preparation.calls == 0 && host.calls == 0 && host.publications == 0,
                  "structural refusal precedes every producer and host callback");
}
inline void preparationFailureContracts(
    NavigationService& service,
    const std::array<engine_detail::ServiceCohortInput, bodyCount>& requests,
    std::array<NavigationServiceOutput, bodyCount>& outputs,
    JointScenePreparation& preparation,
    ServiceHost& host) {
    preparation.failure = 1;
    const auto refused = engine_detail::ServiceUpdate::updateAll(
        service, requests, interval, outputs, preparation, host);
    requireInputs(refused.status == engine_detail::ServiceCohortStatus::preparationRefused
                      && preparation.calls == 1 && host.calls == 0,
                  "joint preparation refusal never reaches native response or host admission");
    preparation.failure = 2;
    bool caught = false;
    try {
        static_cast<void>(engine_detail::ServiceUpdate::updateAll(
            service, requests, interval, outputs, preparation, host));
    } catch (const std::runtime_error& error) {
        caught = std::string_view{error.what()} == "joint preparation failed";
    }
    requireInputs(caught && preparation.calls == 2 && host.calls == 0,
                  "original joint preparation exception propagates without publication");
    preparation.failure = 0;
    preparation.calls = 0;
}
class IntentQuerySupport final : public TrajectoryConstraint {
public:
    explicit IntentQuerySupport(float scale) : box_(scale) {}
    mutable std::size_t calls{};
    TrajectoryConstraintStamp stamp() const override {
        return box_.stamp();
    }
    bool contains(Vec3 point) const override {
        return box_.contains(point);
    }
    bool permitsSegment(Vec3 start, Vec3 end, float radius) const override {
        ++calls;
        return box_.permitsSegment(start, end, radius);
    }

private:
    BoxSupport box_;
};
inline MovementController intentController(float scale,
                                           const std::shared_ptr<IntentQuerySupport>& support) {
    AgentSettings body;
    body.radius = .125F * scale;
    body.halfHeight = .25F * scale;
    MovementControllerSettings settings;
    settings.maximumPredictionSteps = 0;
    MovementController result{nativeProfile(scale, body), settings};
    Path path;
    path.points = {{{0, 0, 3 * scale}}, {{8 * scale, 0, 3 * scale}}};
    requireInputs(result.setMotionPlan(MotionPlan::buildConstrained(
                      std::move(path), support, result.agent().radius, settings.motionPlan)),
                  "native intent probe owns an exact counted box oracle");
    support->calls = 0;
    return result;
}
struct IntentProbeResponse {
    std::optional<NavigationDrivenState> next;
    mutable std::size_t calls{};
    std::optional<NavigationDrivenState>
    operator()(const NavigationDrivenSettings&, const NavigationDrivenState&, float) const {
        ++calls;
        return next;
    }
};
inline void nativeIntentContract(float scale, int category, std::size_t variant) {
    auto leftSupport = std::make_shared<IntentQuerySupport>(scale);
    auto rightSupport = std::make_shared<IntentQuerySupport>(scale);
    auto left = intentController(scale, leftSupport);
    auto right = intentController(scale, rightSupport);
    NavigationDrivenState observed;
    observed.motion.state.transform.translation = {0, 0, 3 * scale};
    const auto intent =
        motion_detail::DrivenPreparedIntent::capture(left, observed.movementState(), interval);
    requireInputs(
        intent && sameProgress(left, right),
        "native geometric capture restores its original tracking before host preparation");
    const auto geometricQueries = leftSupport->calls;
    if (category == 2)
        observed.motion.state.transform.translation.x += scale / 8;
    const auto dt = category == 3 ? interval * 2 : interval;
    auto next = observed;
    next.motion.state.linearVelocity = {scale / 4, 0, 0};
    next.motion.state.transform.translation += next.motion.state.linearVelocity * dt;
    next.observedAcceleration = next.motion.state.linearVelocity / dt;
    next.motion.linearAcceleration = next.observedAcceleration;
    IntentProbeResponse response{next};
    if (category == 4)
        response.next.reset();
    auto& target = category == 1 ? right : left;
    NavigationDrivenSettings settings;
    std::optional<NavigationDrivenStepOrigin> origin;
    const auto result = motion_detail::prepareDrivenResponse(
        target, settings, observed, dt, 1, response, origin, &*intent);
    requireInputs(response.calls == 1 && result.modelSteps == 1,
                  "native cache admission neither repeats nor refunds response production");
    if (category == 0) {
        IntentProbeResponse control{next};
        std::optional<NavigationDrivenStepOrigin> controlOrigin;
        const auto expected = motion_detail::prepareDrivenResponse(
            right, settings, observed, dt, 1, control, controlOrigin);
        requireInputs(
            result.movement.valid && expected.movement.valid && origin == controlOrigin
                && result.next.motion.state.transform == expected.next.motion.state.transform
                && result.next.motion.state.linearVelocity
                       == expected.next.motion.state.linearVelocity
                && sameProgress(left, right) && geometricQueries > 0
                && leftSupport->calls == rightSupport->calls,
            "cached geometry and ordinary native admission have identical facts and oracle calls");
    } else {
        requireInputs(
            result.status == NavigationDrivenStatus::commandRejected && !origin
                && sameProgress(left, right),
            "foreign owner, observation, interval or absent response cannot apply cached tracking");
    }
    std::cout << "native_intent_cache category=" << category << " variant=" << variant
              << " response_calls=" << response.calls << " geometric_queries=" << geometricQueries
              << " cached_queries=" << leftSupport->calls
              << " ordinary_queries=" << rightSupport->calls
              << " admitted=" << (result.movement.valid ? 1 : 0) << '\n';
}
inline void serviceContract(CapturedScene& capture,
                            JoltPhysicsContext& context,
                            const std::array<JPH::BodyID, bodyCount>& ids,
                            const std::array<Vec3, bodyCount>& previous,
                            const JourneyInputs& input,
                            float time,
                            float scale,
                            int category,
                            std::size_t variant,
                            PhysicsBranchWork& work) {
    nativeIntentContract(scale, category, variant);
    const auto initial = capturedFrame(context, ids);
    requireInputs(sameCapturedFrame(capturedFrame(context, ids), initial),
                  "joint Service prediction leaves the live scene unchanged");
    auto memory = std::make_shared<RetainedMemoryBudget>(4 * 1024 * 1024);
    NavigationService service{{}, memory};
    const auto volume = Volume::empty({{-32 * scale, -32 * scale, -32 * scale},
                                       {32 * scale, 32 * scale, 32 * scale}},
                                      {scale})
                            .volume;
    requireInputs(volume && service.registerVolume(volume).has_value(),
                  "Service retains the actual immutable Volume provider");
    const auto shape = JoltPhysicsContextTestAccess::inputs(context).agent;
    std::array<NavigationAgentHandle, bodyCount> agents;
    std::array<NavigationServiceOutput, bodyCount> before, outputs;
    std::array<ServiceBody, bodyCount> bodies;
    NavigationDrivenSettings dynamics;
    dynamics.environment.gravity = context.actuationObservation()->worldGravity;
    const VelocityControlMap map{
        {{Vec3{4 * scale, 0, 0}, {}, Vec3{0, 4 * scale, 0}, {}, {}, {}, Vec3{0, 0, 4 * scale}}}};
    for (std::size_t i = 0; i < bodyCount; ++i) {
        MovementControllerSettings settings;
        settings.maximumPredictionSteps = 0;
        const auto agent = service.registerAgent(nativeProfile(scale, shape), settings);
        requireInputs(agent.has_value(), "Service owns each configured joint-scene agent");
        agents[i] = *agent;
        const auto direction =
            input.desired[i] == Vec3{} ? Vec3{1, 0, 0} : input.desired[i].normalized();
        requireInputs(service
                          .navigate(agents[i],
                                    initial.positions[i],
                                    initial.positions[i] + direction * (8 * scale))
                          .has_value(),
                      "Service owns a real provider route and request");
        before[i] = service.status(agents[i]);
        requireInputs(before[i].state == NavigationServiceState::followingPath,
                      "joint Service starts on the admitted continuous route");
        outputs[i].message = "unpublished group";
        bodies[i].response =
            jointResponse(initial, initial, previous, input, map, dynamics.environment.gravity, i);
    }
    std::array<engine_detail::ServiceMovementCompletion, bodyCount> completions;
    const bool reverse = variant % 2 != 0;
    const std::array<std::size_t, bodyCount> order =
        reverse ? std::array<std::size_t, bodyCount>{2, 1, 0}
                : std::array<std::size_t, bodyCount>{0, 1, 2};
    const std::array requests{
        engine_detail::ServiceCohortInput{
            agents[order[0]], dynamics, bodies[order[0]].response.observed, completions[order[0]]},
        engine_detail::ServiceCohortInput{
            agents[order[1]], dynamics, bodies[order[1]].response.observed, completions[order[1]]},
        engine_detail::ServiceCohortInput{
            agents[order[2]], dynamics, bodies[order[2]].response.observed, completions[order[2]]}};
    ServiceHost host{capture, context, time, category};
    JointSceneResponse source{capture,
                              context,
                              ids,
                              initial,
                              previous,
                              input,
                              map,
                              dynamics.environment.gravity,
                              bodies,
                              category,
                              scale,
                              {},
                              false};
    JointScenePreparation preparation{source, order};
    preflightService(service, requests, outputs, preparation, host, category);
    preparationFailureContracts(service, requests, outputs, preparation, host);
    requireInputs(!source.prepared && work.used() == 3,
                  "preparation refusal/exception performs no prediction or credit refund");
    for (std::size_t i = 0; i < bodyCount; ++i)
        requireInputs(bodies[i].calls == 0 && !completions[i]
                          && sameStatus(service.status(agents[i]), before[i])
                          && outputs[i].message == "unpublished group",
                      "structural refusal leaves native tracking, receipts and outputs untouched");
    const auto result = engine_detail::ServiceUpdate::updateAll(
        service, requests, interval, outputs, preparation, host);
    const bool applied = category == 0;
    const auto& predicted = source.predicted;
    requireInputs(source.prepared, "one joint prediction after all native intents");
    checkServiceResult(result, host, category, order[bodyCount - 1]);
    requireInputs(preparation.calls == 1,
                  "one joint response preparation, never one solve per agent");
    for (std::size_t i = 0; i < bodyCount; ++i) {
        requireInputs(bodies[i].calls == 1,
                      "each actual Service controller consumes one prepared response");
        if (!applied)
            requireInputs(
                sameStatus(service.status(agents[i]), before[i]) && !completions[i]
                    && outputs[order[i]].message == "unpublished group"
                    && !outputs[order[i]].movement.valid,
                "no Service state, receipt or caller output prefix escapes a refused cohort");
        else
            requireInputs(
                completions[i] && outputs[order[i]].request == before[i].request
                    && outputs[order[i]].movement.valid && outputs[order[i]].driven
                    && outputs[order[i]].driven->next.motion.state.transform.translation
                           == predicted.positions[i],
                "all request-bound model publications match the original joint physical candidate");
    }
    requireInputs(sameCapturedFrame(capturedFrame(context, ids), applied ? predicted : initial),
                  "one actual scene response or no physical effect, never an independent-World "
                  "approximation");
    if (applied) {
        const auto* receipt = host.result ? std::get_if<PhysicsStepResult>(&*host.result) : nullptr;
        requireInputs(receipt && receipt->succeeded(), "original actual physics receipt retained");
        requireInputs(work.admit(), "actual cohort read charged before native acknowledgement");
        const auto stamp = context.sourceStamp();
        const auto actual = capturedFrame(context, ids);
        requireInputs(context.currentSource(stamp),
                      "fresh post-application scene read before collective acknowledgement");
        acknowledgeShared(service, completions, bodies, actual, initial);
        for (std::size_t i = 0; i < bodyCount; ++i)
            requireInputs(
                service.status(agents[i]).state == NavigationServiceState::followingPath,
                "nonterminal acknowledgement never fabricates arrival or clears a controller");
    }
    std::cout << "service_collective_intents category=" << category << " variant=" << variant
              << " intents=3 preparation_refusals=1 preparation_exceptions=1 joint_preparations="
              << preparation.calls << '\n';
    std::cout << "service_joint_publication category=" << category << " variant=" << variant
              << " bodies=3 publications=" << host.publications
              << " live_updates=" << (applied ? 1 : 0) << " reverse_inputs=" << reverse
              << " preflight_refused=1 predicted_updates=1 work=" << work.used()
              << " completion_claimed=" << (applied ? 1 : 0) << '\n';
}
} // namespace rgn::test_lab::test::shared_scene
