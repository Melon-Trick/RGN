#pragma once

#include <rgn/engine/agents/navigation_observation_settings.h>
#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/execution/service_update.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/navigation_moving_formation.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/navigation/foundation/navigation_action.h>
#include <rgn/navigation/foundation/navigation_transform.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_formation.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_domain_route.h>
#include <rgn/planning/core/navigation_domain_transition.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/world/volume/volume.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <iostream>
#include <memory>

#include "../../../src/navigation/service/jolt_cohort_attempt.h"
#include "../../../src/physics/application.h"
#include "../../../src/physics/context.h"
#include "../../../src/physics/jolt_context.h"
#include "../../../src/physics/observation/cohort.h"
#include "../../../src/physics/velocity_control_map.h"
#include "../world_inputs_contract.h"
#include "capture.h"
#include "journey.h"
#include "native.h"
#include "service.h"

namespace rgn::test_lab::test::shared_scene {
// Three real bodies share their source context. Setup uses public Service
// registration/action/formation owners; no private state flag is manufactured.
// The existing native operation must refuse the entire mixed group before
// invoking its physical producer, irrespective of request/registration order.
class MixedServiceCapabilityFixture final {
public:
    MixedServiceCapabilityFixture(JoltPhysicsContext& context,
                                  StepCounter& counter,
                                  const std::array<JPH::BodyID, bodyCount>& ids,
                                  const std::array<float, bodyCount>& masses,
                                  const AgentSettings& body,
                                  float scale,
                                  int category,
                                  std::size_t variant)
        : context_(context), counter_(counter), ids_(ids), masses_(masses), body_(body),
          scale_(scale), category_(category), variant_(variant), initial_(context.sceneFrame(ids)),
          offset_{0, 0, body.radius + body.halfHeight}, profile_(nativeProfile(scale, body)),
          order_(orders[(variant / 4) % orders.size()]),
          badBody_(order_[(variant / 4) % bodyCount]) {
        blocked_[badBody_] = true;
        const auto volume = Volume::empty({Vec3{-32, -32, -32} * scale, Vec3{32, 32, 32} * scale});
        requireInputs(bool(volume), "mixed capability provider created");
        const auto provider = service_.registerVolume(volume.volume);
        requireInputs(provider.has_value(), "mixed capability provider retained");
        provider_ = *provider;
        registerMembers();
        if (category_ == 2)
            beginAction();
        if (category_ == 3)
            bindFormation();
    }
    void probe() {
        using engine_detail::ServiceCohortInput;
        const auto stamp = context_.sourceStamp();
        std::array<NavigationServiceOutput, bodyCount> before, outputs;
        for (std::size_t body = 0; body < bodyCount; ++body) {
            before[body] = service_.status(agents_[body]);
            outputs[body].message = "unpublished mixed capability";
        }
        const auto request = [&](std::size_t index) -> ServiceCohortInput {
            const auto body = order_[index];
            return {agents_[body], settings_[body], observed_[body], completions_[body]};
        };
        const std::array requests{request(0), request(1), request(2)};
        PhysicsBranchWork work{32};
        const VelocityControlMap map{{{Vec3{4 * scale_, 0, 0},
                                       {},
                                       Vec3{0, 4 * scale_, 0},
                                       {},
                                       {},
                                       {},
                                       Vec3{0, 0, 4 * scale_}}}};
        navigation_detail::JoltServiceCohortAttempt<bodyCount, bodyCount> attempt{
            {context_,
             ids_,
             masses_,
             agents_,
             order_,
             initial_,
             work,
             0,
             body_.maximumAcceleration,
             offset_,
             map,
             {16384, interval, 0},
             PhysicsApplicationPermission::permitted}};
        const auto result = engine_detail::ServiceUpdate::updateAll(
            service_, requests, interval, outputs, attempt, attempt);
        std::size_t expected{};
        while (expected < bodyCount && !blocked_[order_[expected]])
            ++expected;
        requireInputs(
            expected < bodyCount && result.member == expected
                && result.status == engine_detail::ServiceCohortStatus::memberRefused
                && result.cause
                       == (category_ == 4
                               ? engine_detail::ServiceCohortMemberStatus::invalidInput
                               : engine_detail::ServiceCohortMemberStatus::unsupportedContext)
                && (category_ == 4 ? result.driven == NavigationDrivenStatus::invalidRequest
                                   : !result.driven),
            "mixed refusal retains its original member, cause and stage");
        for (std::size_t body = 0; body < bodyCount; ++body)
            requireInputs(sameStatus(service_.status(agents_[body]), before[body])
                              && !completions_[body] && !outputs[body].movement.valid
                              && outputs[body].message == "unpublished mixed capability",
                          "mixed refusal preserves every neighbour and output/receipt prefix");
        requireInputs(attempt.preparations == 0 && attempt.predictions == 0
                          && attempt.publications == 0 && !attempt.result && work.used() == 0
                          && counter_.calls.load(std::memory_order_relaxed) == 0
                          && context_.currentSource(stamp)
                          && samePhysicsCohortFrame(context_.sceneFrame(ids_), initial_),
                      "unsupported ownership never reaches the physical producer or source");
        if (category_ == 2) {
            const auto pending = service_.pendingAction(agents_[badBody_]);
            requireInputs(pending && pending->execution.id == actionExecution_
                              && service_.status(agents_[badBody_]).state
                                     == NavigationServiceState::executingTransition,
                          "mixed refusal preserves the actual active action owner");
        }
        requireInputs(formation_.point() == 0, "mixed refusal never advances a formation cursor");
        std::cout << "native_mixed_capability category=" << category_ << " variant=" << variant_
                  << " members=" << bodyCount << " member=" << expected
                  << " body=" << order_[expected] << " reverse=" << (variant_ >= 12)
                  << " action=" << (category_ == 2) << " formed=" << formedMembers_
                  << " preparations=" << attempt.preparations << " work=" << work.used()
                  << " publications=" << attempt.publications << " source_updates=0\n";
    }

private:
    static constexpr std::array orders{std::array<std::size_t, 3>{0, 1, 2},
                                       std::array<std::size_t, 3>{0, 2, 1},
                                       std::array<std::size_t, 3>{1, 0, 2},
                                       std::array<std::size_t, 3>{1, 2, 0},
                                       std::array<std::size_t, 3>{2, 0, 1},
                                       std::array<std::size_t, 3>{2, 1, 0}};
    static constexpr auto action = NavAction::fromName("test.mixed-cohort.external");
    void registerMembers() {
        MovementControllerSettings tracking;
        tracking.maximumPredictionSteps = 0;
        for (std::size_t slot = 0; slot < bodyCount; ++slot) {
            const auto body = variant_ >= 12 ? bodyCount - 1 - slot : slot;
            auto profile = profile_;
            if (category_ == 2 && body == badBody_)
                static_cast<void>(profile.actions.allow(action));
            NavigationObservationSettings policy;
            policy.noLocomotion = category_ == 0 && body == badBody_;
            policy.replanOnDeviation = category_ == 1 && body == badBody_;
            const auto agent = service_.registerAgent(profile, tracking, policy);
            requireInputs(agent.has_value(), "mixed agent owns its selected policy");
            agents_[body] = *agent;
            observed_[body] = journeyObservation(initial_, initial_.velocities, {}, body, offset_);
            settings_[body].driver.predictionSteps = category_ == 4 && body == badBody_ ? 0 : 1;
            settings_[body].driver.horizon = interval;
            settings_[body].environment.gravity = context_.actuationObservation()->worldGravity;
            const auto start = observed_[body].motion.state.transform.translation;
            const auto goal = start + Vec3{4 * scale_, 0, 0};
            requireInputs(service_.navigate(*agent, start, goal).has_value()
                              && service_.status(*agent).pathStatus == PathStatus::success,
                          "mixed neighbours retain complete actual provider routes");
        }
    }
    void beginAction() {
        const Vec3 shift{128 * scale_, 0, 0};
        const auto remote = Volume::empty(
            {Vec3{-32, -32, -32} * scale_ + shift, Vec3{32, 32, 32} * scale_ + shift});
        requireInputs(bool(remote), "action target provider created");
        const auto provider = service_.registerVolume(remote.volume);
        requireInputs(provider.has_value(), "action target provider retained");
        NavDomainTransition transition;
        transition.fromProvider = provider_;
        transition.toProvider = *provider;
        transition.entry = observed_[badBody_].motion.state.transform.translation;
        transition.exit = transition.entry + shift;
        transition.action = action;
        requireInputs(
            service_.registerActionHandler(action, NavigationActionRegistration::external())
                && service_.addTransition(transition).has_value()
                && service_.navigate(agents_[badBody_], transition.entry, transition.exit)
                       .has_value(),
            "mixed action route uses an actual registered external traversal");
        const auto entered =
            service_.update(agents_[badBody_], observed_[badBody_].movementState(), interval);
        const auto pending = service_.pendingAction(agents_[badBody_]);
        requireInputs(entered.state == NavigationServiceState::executingTransition && pending,
                      "native action owner is active before mixed preparation");
        actionExecution_ = pending->execution.id;
    }
    void bindFormation() {
        // Select a separated pair from the observed geometry, not a scene/body ID.
        std::array<std::size_t, 2> pair{0, 1};
        float separation{};
        for (std::size_t a = 0; a < bodyCount; ++a)
            for (std::size_t b = a + 1; b < bodyCount; ++b) {
                const auto pairDistance = distance(initial_.positions[a], initial_.positions[b]);
                if (pairDistance > separation) {
                    pair = {a, b};
                    separation = pairDistance;
                }
            }
        blocked_ = {};
        table_ = std::make_shared<NavigationReservations>();
        requireInputs(table_->advance(1, 0) == ReservationStatus::success,
                      "formation reservation clock is explicit");
        std::array<NavigationReservationObservation<NavigationAgentHandle>, 2> members;
        for (std::size_t index = 0; index < pair.size(); ++index) {
            const auto body = pair[index];
            members[index].agent = agents_[body];
            members[index].observed = observed_[body].movementState();
            requireInputs(service_.setReservationExecution(agents_[body],
                                                           NavigationReservationExecution{}
                                                               .source(table_)
                                                               .owner(1, body + 1)
                                                               .body(profile_.radius, offset_)),
                          "formation member retains its actual reservation owner");
            blocked_[body] = true;
        }
        std::array<NavigationTransform, 2> guide;
        guide[0].translation = (members[0].observed.position + members[1].observed.position) * .5F;
        const auto side =
            (members[1].observed.position - members[0].observed.position).normalized();
        guide[0].forward = {side.y, -side.x, 0};
        // Explicit host assembly intent. This ownership test needs an admitted
        // moving formation, not a sub-resolution correction of rounded slots.
        // The original zero-assembly refusal and native progress probe are
        // retained in mixed-service-capabilities-20261103 under KIN-001.
        guide[0].translation += guide[0].forward * (2 * scale_);
        guide[1] = guide[0];
        guide[1].translation += guide[0].forward * (4 * scale_);
        const auto settings =
            NavigationMovingFormationSettings{}
                .behavior(NavigationMovingFormationMode::rigid)
                .layout(NavigationFormationSettings{}
                            .layout(NavigationFormationShape::line)
                            .separation(separation))
                .timing(NavigationMotionScheduleSettings{}.step(.125F).steps(256).hold(.25))
                .probe(4 * scale_, .25F * scale_);
        formation_ = service_.prepareMovingFormation(*table_, members, guide, settings);
        if (formation_.timeline().status != PathStatus::success) {
            const auto& failure = formation_.timeline();
            std::cerr << "mixed_formation_setup status=" << static_cast<int>(failure.status)
                      << " failure=" << static_cast<int>(failure.failure)
                      << " checks=" << failure.checks << " steps=" << failure.steps
                      << " agent=" << failure.failedAgent << " frame=" << failure.failedFrame
                      << " separation=" << separation << " radius=" << profile_.radius
                      << " velocity0=" << members[0].observed.velocity.length()
                      << " velocity1=" << members[1].observed.velocity.length() << '\n';
        }
        requireInputs(formation_.timeline().status == PathStatus::success
                          && formation_.timeline().tracks.size() == pair.size(),
                      "actual admitted two-member formation precedes the mixed cohort");
        formedMembers_ = pair.size();
    }
    JoltPhysicsContext& context_;
    StepCounter& counter_;
    const std::array<JPH::BodyID, bodyCount>& ids_;
    const std::array<float, bodyCount>& masses_;
    const AgentSettings& body_;
    float scale_;
    int category_;
    std::size_t variant_;
    CapturedFrame initial_;
    Vec3 offset_;
    NavigationAgentProfile profile_;
    NavigationService service_;
    NavProviderId provider_;
    std::array<NavigationAgentHandle, bodyCount> agents_;
    std::array<NavigationDrivenState, bodyCount> observed_;
    std::array<NavigationDrivenSettings, bodyCount> settings_;
    std::array<engine_detail::ServiceMovementCompletion, bodyCount> completions_;
    std::array<std::size_t, bodyCount> order_;
    std::array<bool, bodyCount> blocked_{};
    std::size_t badBody_{}, formedMembers_{};
    NavigationActionExecutionId actionExecution_{};
    std::shared_ptr<NavigationReservations> table_;
    NavigationServiceMovingFormation formation_;
};
} // namespace rgn::test_lab::test::shared_scene
