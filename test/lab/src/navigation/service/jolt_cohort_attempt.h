#pragma once
#include <rgn/engine/session/execution/service_update.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <utility>

#include "../../physics/application.h"
#include "../../physics/context.h"
#include "../../physics/jolt_cohort_branch.h"
#include "../../physics/jolt_cohort_dynamics.h"
#include "../../physics/jolt_context.h"
#include "../../physics/motion_cohort_driver_rollout.h"
#include "../../physics/observation/cohort.h"
#include "../../physics/velocity_control_map.h"

namespace rgn::test_lab::navigation_detail {
using physics_detail::CohortMotionDriverSource;
using physics_detail::JoltCohortBranch;
using physics_detail::JoltCohortBranchSettings;
using physics_detail::JoltCohortDynamics;
using physics_detail::JoltPhysicsContext;
using physics_detail::PhysicsApplicationPermission;
using physics_detail::PhysicsApplicationResult;
using physics_detail::PhysicsBranchWork;
using physics_detail::PhysicsCohortFrame;
using physics_detail::PhysicsCohortMotionDriverRollout;
using physics_detail::requireCohortBranch;
using physics_detail::samePhysicsCohortFrame;
using physics_detail::VelocityControlMap;

// Synchronous caller-owned read-set. References outlive the attempt; the host
// serializes context, agents, profiles, source and work until admission returns.
// Scalar policy/map/capture settings are explicit values, never derived defaults.
// N active agents form the physical prefix [0,N); order maps request positions
// to this prefix. All Bodies remain dynamic participants in the same solver.
template <std::size_t Bodies, std::size_t N>
struct JoltServiceCohortSource {
    JoltPhysicsContext& context;
    const std::array<JPH::BodyID, Bodies>& ids;
    const std::array<float, Bodies>& masses;
    const std::array<NavigationAgentHandle, N>& agents;
    const std::array<std::size_t, N>& order;
    const PhysicsCohortFrame<Bodies>& frame;
    PhysicsBranchWork& work;
    float time;
    float maximumAcceleration;
    Vec3 anchorOffset;
    VelocityControlMap controls;
    JoltCohortBranchSettings settings;
    PhysicsApplicationPermission permission;
};

// Native Lab composition of the existing Service and physics contracts. Intent
// capture/publication remains in Service, fitting remains in Motion, and the
// native branch owns the closed candidate and its source/permission gate. The
// context alone advances live physics, after successful logical publication;
// a later backend error/exception is not a rollback of that publication.
// One preparation and one branch application; no retry, grant renewal or implicit
// stop. No Service input span, publication callback or reference escapes its call.
// For B=bodyCount, N active members and F<=N fits, own preparation/copy work is
// O(N + B + F*B); Motion search/solver/queries/callbacks and allocation/reclamation
// costs remain separate. Fixed attempt metadata O(N+B). The native capture keeps
// O(B) observations without the former fixture's R expected frames (O(B*R)); this
// removes unused retained data, not solver work. Worker, payload capacity P and
// allocator/control-block overhead retain their separate contracts and costs.
// Measured owner sizes: jolt-service-cohort-owner-20261102. No CPU/RSS gain claimed.
template <std::size_t bodyCount, std::size_t N>
class JoltServiceCohortAttempt : public engine_detail::IServiceCohortPreparation,
                                 public engine_detail::IServiceCohortAdmission {
    static_assert(N > 0 && N <= bodyCount);
    using Branch = JoltCohortBranch<JoltCohortDynamics<bodyCount>>;
    using Inputs = typename Branch::JourneyInputs;
    using CapturedFrame = PhysicsCohortFrame<bodyCount>;

public:
    explicit JoltServiceCohortAttempt(JoltServiceCohortSource<bodyCount, N> source)
        : cfg_(std::move(source)) {}
    JoltServiceCohortAttempt(const JoltServiceCohortAttempt&) = delete;
    JoltServiceCohortAttempt& operator=(const JoltServiceCohortAttempt&) = delete;
    JoltServiceCohortAttempt(JoltServiceCohortAttempt&&) = delete;
    JoltServiceCohortAttempt& operator=(JoltServiceCohortAttempt&&) = delete;
    ~JoltServiceCohortAttempt() override = default;
    std::array<NavigationMotionControl, bodyCount> controls;
    CapturedFrame predicted;
    std::size_t preparations{}, publications{};
    std::size_t predictions{}, fits{}, reused{};
    std::array<double, N> velocityViolations{};
    std::optional<PhysicsApplicationResult<PhysicsStepResult>> result;
    bool prepare(std::span<const engine_detail::ServiceCohortIntent> intents,
                 float dt,
                 std::span<engine_detail::ServiceCohortResponse> responses) override {
        requireCohortBranch(preparations++ == 0 && intents.size() == N && responses.size() == N
                                && dt == cfg_.settings.interval,
                            "one complete native-intent cohort before physical prediction");
        Inputs input{{}, cfg_.masses, cfg_.maximumAcceleration};
        std::array<bool, N> seen{};
        for (std::size_t i = 0; i < N; ++i) {
            const auto body = cfg_.order[i];
            requireCohortBranch(body < N && !seen[body],
                                "physical member mapping is a permutation of the active prefix");
            seen[body] = true;
            requireCohortBranch(intents[i].agent == cfg_.agents[body] && intents[i].movement.valid,
                                "native intent remains associated with its physical body");
            const auto control = cfg_.controls.controlForSpeedPreference(
                intents[i].movement.desiredVelocity,
                std::min(intents[i].movement.desiredSpeed, intents[i].profile.maximumSpeed));
            if (!control)
                return false;
            input.desired[body] = cfg_.controls.request(*control);
            controls[body] = *control;
        }
        capture_ =
            Branch::capture(cfg_.context, cfg_.ids, input, cfg_.time, cfg_.settings, cfg_.work);
        predicted = capture_->evaluate(input.desired);
        ++predictions;
        for (std::size_t i = 0; i < N; ++i) {
            const auto body = cfg_.order[i];
            const auto& intent = intents[i];
            if (motion_detail::permitsDrivenVelocity(intent.profile,
                                                     intent.observed.motion.state.linearVelocity,
                                                     intent.observed.observedAcceleration,
                                                     predicted.velocities[body],
                                                     dt))
                continue;
            const CohortMotionDriverSource driverSource{
                intent.observed.motion, intent.settings.environment.gravity, dt};
            PhysicsCohortMotionDriverRollout<bodyCount, Branch> rollout{
                *capture_, input.desired, cfg_.controls, driverSource, body, cfg_.anchorOffset};
            const motion_detail::MotionDriverTarget target{
                intent.movement.desiredVelocity,
                intent.observed.motion.state.transform.forward,
                {},
                &intent.profile,
                intent.observed.observedAcceleration};
            ++fits;
            const auto fit = motion_detail::driveMotionTarget(rollout,
                                                              intent.settings.driver,
                                                              intent.settings.environment,
                                                              intent.observed.motion.state,
                                                              intent.observed.control,
                                                              target,
                                                              dt);
            requireCohortBranch(fit.result.modelSteps == rollout.evaluationCount(),
                                "native work reports every actual joint fitting integration");
            predictions += rollout.evaluationCount();
            reused += rollout.reuseCount();
            controls[body] = fit.result.control;
            input.desired[body] = cfg_.controls.request(fit.result.control);
            predicted = rollout.lastFrame();
        }
        requireCohortBranch(samePhysicsCohortFrame(cfg_.context.sceneFrame(cfg_.ids), cfg_.frame),
                            "joint prediction never writes the live scene");
        for (std::size_t i = 0; i < N; ++i) {
            const auto body = cfg_.order[i];
            auto next = intents[i].observed;
            next.motion.state.transform.translation = predicted.positions[body] - cfg_.anchorOffset;
            next.motion.state.linearVelocity = predicted.velocities[body];
            next.observedAcceleration =
                (predicted.velocities[body] - cfg_.frame.velocities[body]) / cfg_.settings.interval;
            next.motion.linearAcceleration = next.observedAcceleration;
            next.control = controls[body];
            velocityViolations[i] = motion_detail::drivenVelocityViolation(
                intents[i].profile,
                intents[i].observed.motion.state.linearVelocity,
                intents[i].observed.observedAcceleration,
                next.motion.state.linearVelocity,
                dt);
            responses[i] = {next, predictions};
        }
        return true;
    }
    void admit(engine_detail::IServiceCohortPublication& publication) override {
        requireCohortBranch(capture_ != nullptr,
                            "application belongs to its prepared captured source");
        result = capture_->applySource(cfg_.context, cfg_.time, cfg_.permission, [&]() noexcept {
            const bool published = publication.publish();
            publications += published ? 1U : 0U;
            return published;
        });
    }

private:
    JoltServiceCohortSource<bodyCount, N> cfg_;
    std::unique_ptr<Branch> capture_;
};
} // namespace rgn::test_lab::navigation_detail
