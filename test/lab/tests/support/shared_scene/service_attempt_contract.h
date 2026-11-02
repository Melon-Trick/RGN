#pragma once
#include <rgn/engine/agents/navigation_observation_settings.h>
#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/execution/service_update.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/world/volume/volume.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <iostream>
#include <variant>

#include "../../../src/navigation/service/jolt_cohort_attempt.h"
#include "../../../src/physics/application.h"
#include "../../../src/physics/context.h"
#include "../../../src/physics/jolt_context.h"
#include "../../../src/physics/observation/cohort.h"
#include "../../../src/physics/velocity_control_map.h"
#include "../world_inputs_contract.h"
#include "capture.h"
#include "native.h"
#include "service.h"

namespace rgn::test_lab::test::shared_scene {
class AttemptPublication final : public engine_detail::IServiceCohortPublication {
public:
    explicit AttemptPublication(bool accepted) : accepted_(accepted) {}
    bool publish() noexcept override {
        ++calls;
        return accepted_;
    }
    std::size_t calls{};

private:
    bool accepted_;
};
// Exercises the actual native adapter directly, not the Journey fault subclass.
// The one-body backend complements the unchanged three-body Service journeys.
inline void serviceAttemptContract(JoltPhysicsContext& context,
                                   StepCounter& counter,
                                   const AgentSettings& body,
                                   float scale,
                                   int category,
                                   std::size_t variant) {
    using Attempt = navigation_detail::JoltServiceCohortAttempt<1, 1>;
    requireInputs(context.allowSleeping(true), "source policy selected before attempt capture");
    const std::array ids{context.sceneBodyRoles()[1]};
    const std::array masses{body.mass};
    const std::array agents{NavigationAgentHandle{0, 1}};
    const std::array<std::size_t, 1> order{0};
    const auto original = context.sceneFrame(ids);
    const auto initialStamp = context.sourceStamp();
    const Vec3 offset{0, 0, body.radius + body.halfHeight};
    const VelocityControlMap map{
        {{Vec3{4 * scale, 0, 0}, {}, Vec3{0, 4 * scale, 0}, {}, {}, {}, Vec3{0, 0, 4 * scale}}}};
    PhysicsBranchWork work{32};
    NavigationDrivenState observed;
    observed.motion.state.transform.translation = original.positions[0] - offset;
    observed.motion.state.linearVelocity = original.velocities[0];
    auto profile = nativeProfile(scale, body);
    MovementCommand movement;
    movement.valid = true;
    movement.desiredVelocity = {scale, 0, 0};
    movement.desiredSpeed = scale;
    NavigationDrivenSettings settings;
    settings.driver.predictionSteps = 1;
    settings.driver.horizon = interval;
    settings.environment.gravity = context.actuationObservation()->worldGravity;
    const std::array intents{
        engine_detail::ServiceCohortIntent{agents[0], profile, movement, settings, observed}};
    std::array<engine_detail::ServiceCohortResponse, 1> responses;
    Attempt attempt{{context,
                     ids,
                     masses,
                     agents,
                     order,
                     original,
                     work,
                     0,
                     body.maximumAcceleration,
                     offset,
                     map,
                     {16384, interval, 0},
                     category == 1 ? PhysicsApplicationPermission::denied
                                   : PhysicsApplicationPermission::permitted}};
    requireInputs(attempt.prepare(intents, interval, responses) && responses[0].next
                      && attempt.preparations == 1 && attempt.predictions == 1 && attempt.fits == 0
                      && responses[0].modelSteps == 1 && work.used() == 5
                      && counter.calls.load(std::memory_order_relaxed) == 0
                      && samePhysicsCohortFrame(context.sceneFrame(ids), original),
                  "native preparation owns the joint candidate without publication/source writes");
    if (category == 2)
        requireInputs(context.allowSleeping(false), "late host source mutation before native gate");
    AttemptPublication publication{category != 3};
    attempt.admit(publication);
    const bool applied = category == 0 || category == 4;
    requireInputs(attempt.result.has_value(), "native admission keeps its original typed receipt");
    if (applied) {
        requireInputs(std::holds_alternative<PhysicsStepResult>(*attempt.result)
                          && std::get<PhysicsStepResult>(*attempt.result).succeeded()
                          && samePhysicsCohortFrame(context.sceneFrame(ids), attempt.predicted),
                      "publication precedes one exact physical application");
    } else if (category == 1)
        requireInputs(std::get<PhysicsApplicationRefusal>(*attempt.result)
                          == PhysicsApplicationRefusal::permissionDenied,
                      "permission refusal cannot publish or apply");
    else if (category == 2)
        requireInputs(std::get<PhysicsBranchFailure>(*attempt.result)
                          == PhysicsBranchFailure::staleSource,
                      "source invalidation retains its native refusal");
    else
        requireInputs(std::get<PhysicsApplicationRefusal>(*attempt.result)
                          == PhysicsApplicationRefusal::publicationRefused,
                      "false publication cannot apply physics");
    if (category == 4) {
        attempt.admit(publication);
        requireInputs(std::get<PhysicsApplicationRefusal>(*attempt.result)
                          == PhysicsApplicationRefusal::alreadyAttempted,
                      "consumed application cannot renew its grant or retry");
    }
    const auto updates = counter.calls.load(std::memory_order_relaxed);
    const auto calls = category == 1 || category == 2 ? 0U : 1U;
    requireInputs(updates == (applied ? 1U : 0U) && publication.calls == calls
                      && attempt.publications == (applied ? 1U : 0U)
                      && work.used()
                             == (category == 1   ? 6U
                                 : category == 4 ? 8U
                                                 : 7U),
                  "native attempt preserves ordering, unique application and cumulative credits");
    if (!applied)
        requireInputs(
            samePhysicsCohortFrame(context.sceneFrame(ids), original)
                && (category == 2 || context.currentSource(initialStamp)),
            "refusal preserves source motion; only explicit host edit invalidates its stamp");
    std::cout << "native_service_attempt category=" << category << " variant=" << variant
              << " predictions=" << attempt.predictions << " work=" << work.used()
              << " publications=" << attempt.publications << " callbacks=" << publication.calls
              << " source_updates=" << updates << " native_capture_bytes=" << sizeof(NativeCohort)
              << " fixture_capture_bytes=" << sizeof(CapturedScene) << '\n';
}
// The production Service owns capability selection. These calls exercise its
// real gates with a real physical producer; expected refusals are test inputs,
// never a consumer allowlist or a declaration of SDK-wide support.
inline void serviceCapabilityContract(JoltPhysicsContext& context,
                                      StepCounter& counter,
                                      const AgentSettings& body,
                                      float scale,
                                      int category,
                                      std::size_t variant) {
    requireInputs(context.allowSleeping(true), "capability source selected before preparation");
    const std::array ids{context.sceneBodyRoles()[1]};
    const std::array masses{body.mass};
    const std::array<std::size_t, 1> order{0};
    const auto original = context.sceneFrame(ids);
    const auto stamp = context.sourceStamp();
    const Vec3 offset{0, 0, body.radius + body.halfHeight};
    NavigationDrivenState observed;
    observed.motion.state.transform.translation = original.positions[0] - offset;
    observed.motion.state.linearVelocity = original.velocities[0];
    NavigationService service;
    const auto volume = Volume::empty({Vec3{-32, -32, -32} * scale, Vec3{32, 32, 32} * scale});
    requireInputs(volume && service.registerVolume(volume.volume), "capability provider retained");
    MovementControllerSettings tracking;
    tracking.maximumPredictionSteps = 0;
    NavigationObservationSettings observation;
    observation.noLocomotion = category == 1;
    observation.replanOnDeviation = category == 2;
    const auto agent = service.registerAgent(nativeProfile(scale, body), tracking, observation);
    requireInputs(agent.has_value(), "capability agent owns its observation policy");
    const std::array agents{*agent};
    const auto start = observed.motion.state.transform.translation;
    const Vec3 goal = start + Vec3{variant >= 12 ? -4 * scale : 4 * scale, 0, 0};
    requireInputs(service.navigate(*agent, start, goal).has_value()
                      && service.status(*agent).pathStatus == PathStatus::success,
                  "capability test starts with an actual complete provider route");
    if (category == 3)
        requireInputs(service.cancel(*agent), "host cancels before cohort attempt");
    NavigationDrivenSettings settings;
    settings.driver.predictionSteps = category == 4 ? 0 : 1;
    settings.driver.horizon = interval;
    settings.environment.gravity = context.actuationObservation()->worldGravity;
    PhysicsBranchWork work{32};
    const VelocityControlMap map{
        {{Vec3{4 * scale, 0, 0}, {}, Vec3{0, 4 * scale, 0}, {}, {}, {}, Vec3{0, 0, 4 * scale}}}};
    navigation_detail::JoltServiceCohortAttempt<1, 1> attempt{
        {context,
         ids,
         masses,
         agents,
         order,
         original,
         work,
         0,
         body.maximumAcceleration,
         offset,
         map,
         {16384, interval, 0},
         PhysicsApplicationPermission::permitted}};
    engine_detail::ServiceMovementCompletion completion;
    const std::array requests{
        engine_detail::ServiceCohortInput{*agent, settings, observed, completion}};
    std::array<NavigationServiceOutput, 1> outputs;
    outputs[0].message = "unpublished capability";
    const auto before = service.status(*agent);
    const auto result = engine_detail::ServiceUpdate::updateAll(
        service, requests, interval, outputs, attempt, attempt);
    const bool accepted = category == 0;
    requireInputs(result.status
                      == (accepted ? engine_detail::ServiceCohortStatus::published
                                   : engine_detail::ServiceCohortStatus::memberRefused),
                  "real native capability gate keeps the exact stage result");
    if (accepted) {
        requireInputs(!result.member && attempt.preparations == 1 && attempt.predictions == 1
                          && attempt.publications == 1 && completion && outputs[0].movement.valid
                          && outputs[0].driven && attempt.result
                          && std::get<PhysicsStepResult>(*attempt.result).succeeded()
                          && samePhysicsCohortFrame(context.sceneFrame(ids), attempt.predicted)
                          && work.used() == 7,
                      "continuous capability reaches one actual prepared publication/application");
    } else {
        const auto expected = category == 4
                                  ? engine_detail::ServiceCohortMemberStatus::invalidInput
                                  : engine_detail::ServiceCohortMemberStatus::unsupportedContext;
        requireInputs(
            result.member == 0 && result.cause == expected
                && (category == 4 ? result.driven == NavigationDrivenStatus::invalidRequest
                                  : !result.driven)
                && attempt.preparations == 0 && attempt.predictions == 0
                && attempt.publications == 0 && !attempt.result && !completion
                && !outputs[0].movement.valid && outputs[0].message == "unpublished capability"
                && sameStatus(service.status(*agent), before) && context.currentSource(stamp)
                && samePhysicsCohortFrame(context.sceneFrame(ids), original) && work.used() == 0,
            "unsupported/invalid native context refuses before producer, physics or output prefix");
    }
    const auto updates = counter.calls.load(std::memory_order_relaxed);
    requireInputs(updates == (accepted ? 1U : 0U),
                  "capability refusal cannot advance live physics");
    std::cout << "native_service_capability category=" << category << " variant=" << variant
              << " status=" << static_cast<int>(result.status)
              << " cause=" << static_cast<int>(result.cause)
              << " preparations=" << attempt.preparations << " predictions=" << attempt.predictions
              << " publications=" << attempt.publications << " work=" << work.used()
              << " source_updates=" << updates << '\n';
}
} // namespace rgn::test_lab::test::shared_scene
