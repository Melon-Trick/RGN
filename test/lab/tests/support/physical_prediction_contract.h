#pragma once

#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/preparation/driven_step.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/following/navigation_progress_monitor.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_segment_query.h>

#include <cmath>
#include <cstddef>
#include <iostream>
#include <memory>
#include <optional>
#include <utility>

#include "../../src/physics/context.h"
#include "../../src/physics/driven_prediction.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "../../src/physics/velocity_control_map.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::physical_prediction {
using namespace physics_detail;
enum class Case {
    disabled,
    prefix,
    refused,
    exception,
    quota
};
struct Failure {};
class Box final : public TrajectoryConstraint {
public:
    Vec3 direction;
    float scale;
    Box(Vec3 axis, float size) : direction(axis), scale(size) {}
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 1, 1};
    }
    bool contains(Vec3 p) const override {
        return permitsSegment(p, p, 0);
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        const auto inside = [&](Vec3 p) {
            const auto x = dot(p, direction);
            return p.finite() && x + radius <= .05F * scale && x - radius >= -2 * scale
                   && std::abs(p.y) + radius <= scale && std::abs(p.z) + radius <= scale;
        };
        return validTrajectorySegmentInput(a, b, radius) && inside(a) && inside(b);
    }
};
// Independent linear replay implementation: no Jolt, World or application API.
// Snapshot/control law is intentionally simple so source chaining is observable.
class Branch final {
public:
    PhysicsLinearBranchSource root;
    PhysicsState current;
    float time{}, scale;
    Case kind;
    bool active{};
    std::size_t rootRestarts{}, rootSteps{}, captures{}, futureRestarts{}, futureSteps{};
    Branch(float size, float sign, Case fault)
        : root{{.velocity = {.5F * sign * size, 0, 0}, .active = true}, {}, 0},
          current(root.observation), scale(size), kind(fault) {}
    std::optional<PhysicsLinearBranchSource> linearSource() const {
        return root;
    }
    PhysicsBranchFailure restart() {
        requireInputs(!active, "original replay waits until scoped source is released");
        ++rootRestarts;
        current = root.observation;
        time = root.simulationTime;
        return PhysicsBranchFailure::none;
    }
    PhysicsBranchStep advance(Vec3 desired, float dt, bool future) {
        if (future)
            ++futureSteps;
        else
            ++rootSteps;
        current.velocity = desired;
        current.position += desired * dt;
        if (future && kind == Case::refused)
            current.position.y = 4 * scale;
        time += dt;
        return {PhysicsBranchFailure::none,
                PhysicsStepResult{
                    PhysicsStepPhase::completed, PhysicsStepFailure::none, current, double(dt), 0},
                time};
    }
    PhysicsBranchStep step(Vec3 desired, float dt) {
        requireInputs(!active, "actual source never borrows the future worker view");
        return advance(desired, dt, false);
    }
    class View final {
    public:
        Branch& owner;
        PhysicsLinearBranchSource source;
        explicit View(Branch& branch) : owner(branch), source{branch.current, {}, branch.time} {
            owner.active = true;
        }
        ~View() {
            owner.active = false;
        }
        View(const View&) = delete;
        View& operator=(const View&) = delete;
        View(View&&) = delete;
        View& operator=(View&&) = delete;
        std::optional<PhysicsLinearBranchSource> linearSource() const {
            return source;
        }
        PhysicsBranchFailure restart() {
            ++owner.futureRestarts;
            owner.current = source.observation;
            owner.time = source.simulationTime;
            return PhysicsBranchFailure::none;
        }
        PhysicsBranchStep step(Vec3 desired, float dt) {
            return owner.advance(desired, dt, true);
        }
    };
    template <class Consumer>
    decltype(auto) withCurrentSource(Consumer&& consumer) {
        ++captures;
        if (kind == Case::exception)
            throw Failure{};
        if (kind == Case::quota)
            throw PhysicsRolloutError{PhysicsBranchFailure::workLimit, std::nullopt};
        requireInputs(!active, "only one source view at a time");
        View source{*this};
        return std::forward<Consumer>(consumer)(source);
    }
};
static_assert(ContinuingPhysicsBranch<Branch>);
inline MovementController controller(float scale, Vec3 direction, std::size_t steps) {
    NavigationAgentProfile profile;
    profile.radius = .001F * scale;
    profile.height = .002F * scale;
    profile.maximumSpeed = 2 * scale;
    profile.maximumAcceleration = profile.maximumDeceleration = 8 * scale;
    profile.maximumJerk = 64 * scale;
    static_cast<void>(profile.domains.allow(navigation_domains::volume));
    MovementControllerSettings tracking;
    tracking.predictionSteps(steps);
    tracking.waypointTolerance = tracking.arrivalTolerance = .01F * scale;
    tracking.lookAheadDistance = .25F * scale;
    tracking.slowdownDistance = .25F * scale;
    MovementController result{profile, tracking};
    Path path;
    path.points = {PathPoint{{}}, PathPoint{-direction * scale}};
    for (auto& p : path.points) {
        p.direction = p.facingDirection = -direction;
        p.recommendedSpeed = scale;
        p.clearance = scale;
    }
    const auto plan =
        MotionPlan::buildConstrained(path, std::make_shared<Box>(direction, scale), profile.radius);
    requireInputs(result.setMotionPlan(plan), "convex retained support fixture installed");
    return result;
}
inline void sameProgress(const NavigationProgressSnapshot& before,
                         const MovementController& controller) {
    const auto after = controller.progress();
    requireInputs(after.status == before.status && after.pathPointIndex == before.pathPointIndex
                      && after.secondsWithoutProgress == before.secondsWithoutProgress
                      && after.referenceRemainingDistance == before.referenceRemainingDistance,
                  "failed prediction cannot publish tracking");
}
class Selection final : public motion_detail::IDrivenIntentSelection {
public:
    std::size_t accepted;
    mutable std::size_t calls{};
    explicit Selection(std::size_t count) : accepted(count) {}
    motion_detail::DrivenIntentSelection select(const MovementCommand&) const override {
        return ++calls > accepted ? motion_detail::DrivenIntentSelection::deferBody
                                  : motion_detail::DrivenIntentSelection::prepareBody;
    }
};
template <bool Deferred = false>
inline void one(float scale, float sign, Case kind, std::size_t acceptedIntents = 0) {
    constexpr float dt = 1.F / 64;
    const Vec3 direction{sign, 0, 0};
    auto cursor = controller(scale, direction, kind == Case::disabled ? 0U : 3U);
    Branch branch{scale, sign, kind};
    const auto before = cursor.progress();
    const auto original = branch.root.observation;
    const VelocityControlMap map{
        {{Vec3{scale, 0, 0}, {}, Vec3{0, scale, 0}, {}, {}, {}, Vec3{0, 0, scale}}}};
    const PhysicsMotionDriverRollout root{branch, map, Vec3{}};
    NavigationDrivenState observed;
    observed.motion.state = root.sourceState();
    observed.control.throttle = .5F * sign;
    NavigationDrivenSettings settings;
    settings.parkingEnabled = false;
    settings.environment.gravity = {};
    settings.driver.horizon = dt;
    settings.driver.predictionSteps = settings.driver.sweeps = 1;
    settings.driver.orientationWeight = settings.driver.angularVelocityWeight = 0;
    std::optional<NavigationDrivenStepOrigin> origin = NavigationDrivenStepOrigin::hostParking;
    const Selection selection{acceptedIntents};
    bool refused{};
    try {
        const auto result = preparePhysicalDrivenMovement(
            cursor,
            branch,
            {root, settings, observed, map, {}, dt, Deferred ? &selection : nullptr},
            &origin);
        if constexpr (Deferred) {
            requireInputs(result.step.deferredIntent && result.step.movement.modelSteps > 0
                              && !origin && branch.rootSteps == 0 && branch.futureSteps > 0
                              && sameInputState(branch.root.observation, original)
                              && !branch.active,
                          "deferred actual body retains prefix work without preparing the root");
            sameProgress(before, cursor);
            return;
        }
        requireInputs(kind != Case::exception && kind != Case::quota
                          && result.step.movement.movement.valid
                          && origin == NavigationDrivenStepOrigin::model,
                      "actual preparation has its original source and provenance");
        requireInputs(
            result.requested == (kind != Case::disabled)
                && result.previewSteps
                       == (kind == Case::disabled  ? 0U
                           : kind == Case::refused ? 1U
                                                   : 3U)
                && result.anticipated == (kind == Case::refused) && branch.rootSteps > 0,
            "configured bound, scoped chaining and factual refusal drive one actual preparation");
        const auto velocity = map.request(result.step.movement.next.control);
        requireInputs(result.step.movement.next.motion.state.transform.translation
                              == original.position + velocity * dt
                          && result.step.movement.next.motion.state.linearVelocity == velocity,
                      "actual response starts at the root, never at the last forecast pose");
        if (kind == Case::disabled) {
            auto direct = controller(scale, direction, 0);
            Branch reference{scale, sign, Case::disabled};
            const PhysicsMotionDriverRollout ordinary{reference, map, Vec3{}};
            const auto legacy = motion_detail::prepareDrivenStep(
                direct, ordinary, settings, observed, dt, false, nullptr, nullptr);
            requireInputs(
                result.step.movement.modelSteps == legacy.movement.modelSteps
                    && result.step.movement.next.motion.state.transform
                           == legacy.movement.next.motion.state.transform
                    && result.step.movement.next.control.throttle
                           == legacy.movement.next.control.throttle
                    && branch.captures == 0 && branch.futureSteps == 0,
                "zero prediction preserves ordinary work/control and performs no scoped capture");
        }
    } catch (const Failure&) {
        refused = kind == Case::exception;
    } catch (const PhysicsRolloutError& error) {
        refused = kind == Case::quota && error.cause == PhysicsBranchFailure::workLimit;
    }
    requireInputs(refused == (kind == Case::exception || kind == Case::quota)
                      && sameInputState(branch.root.observation, original) && !branch.active,
                  "source remains owned, exceptions preserve type and views cannot escape");
    if (refused) {
        requireInputs(!origin && branch.rootRestarts == 1 && branch.captures == 1
                          && branch.rootSteps == 0,
                      "failed setup stays charged and cannot retry or prepare an actual body");
        sameProgress(before, cursor);
    }
}
inline void run() {
    for (float scale : {.5F, 1.F, 2.F})
        for (float sign : {-1.F, 1.F}) {
            for (auto kind :
                 {Case::disabled, Case::prefix, Case::refused, Case::exception, Case::quota})
                one(scale, sign, kind);
            one<true>(scale, sign, Case::prefix, 1);
            one<true>(scale, sign, Case::prefix, 3);
        }
    std::cout << "physical_prediction variants=6 categories=5 deferred=12\n";
}
} // namespace rgn::test_lab::test::physical_prediction
