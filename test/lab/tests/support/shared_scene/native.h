#pragma once

#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/preparation/driven_response.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <array>
#include <cstddef>
#include <iostream>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>
#include <variant>

#include "../../../src/physics/application.h"
#include "../../../src/physics/context.h"
#include "../../../src/physics/jolt_context.h"
#include "../../../src/physics/velocity_control_map.h"
#include "../world_inputs_contract.h"
#include "capture.h"

namespace rgn::test_lab::test::shared_scene {
// Exact convex fixture oracle: an inset box contains the whole chord iff it
// contains both endpoints. No claim about other agents or Jolt contact support.
class BoxSupport final : public TrajectoryConstraint {
public:
    explicit BoxSupport(float scale)
        : box_{{-32 * scale, -32 * scale, -32 * scale}, {32 * scale, 32 * scale, 32 * scale}} {}
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 1, 0};
    }
    bool contains(Vec3 point) const override {
        return point.finite() && box_.contains(point);
    }
    bool permitsSegment(Vec3 start, Vec3 end, float radius) const override {
        return radius >= 0 && start.finite() && end.finite()
               && box_.expanded(-radius).contains(start) && box_.expanded(-radius).contains(end);
    }

private:
    Aabb box_;
};
struct JointResponse {
    NavigationDrivenState observed, next;
    Vec3 gravity;
    float interval;
    std::optional<NavigationDrivenState> operator()(const NavigationDrivenSettings& settings,
                                                    const NavigationDrivenState& source,
                                                    float dt) const {
        requireInputs(
            dt == interval && settings.environment.gravity == gravity
                && source.motion.state.transform == observed.motion.state.transform
                && source.motion.state.linearVelocity == observed.motion.state.linearVelocity
                && source.motion.state.angularVelocity == observed.motion.state.angularVelocity
                && source.motion.state.engineSpeedRadians
                       == observed.motion.state.engineSpeedRadians
                && source.motion.state.gear == observed.motion.state.gear
                && source.motion.linearAcceleration == observed.motion.linearAcceleration
                && source.observedAcceleration == observed.observedAcceleration
                && source.support == observed.support
                && source.control.throttle == observed.control.throttle
                && source.control.brake == observed.control.brake
                && source.control.steering == observed.control.steering
                && source.control.pitch == observed.control.pitch
                && source.control.yaw == observed.control.yaw
                && source.control.roll == observed.control.roll
                && source.control.lift == observed.control.lift,
            "native response is bound to the original joint snapshot/frame/interval");
        return next;
    }
};
static_assert(motion_detail::DrivenResponsePreparation<JointResponse>);
inline NavigationAgentProfile nativeProfile(float scale, const AgentSettings& body) {
    NavigationAgentProfile profile;
    profile.domains = NavigationDomainSet{navigation_domains::volume};
    // Volume oracle uses a sphere enclosing the actual upright capsule.
    profile.radius = body.radius + body.halfHeight;
    profile.height = 2 * (body.radius + body.halfHeight);
    profile.maximumSpeed = 2 * scale;
    profile.maximumAcceleration = profile.maximumDeceleration = 32 * scale;
    profile.maximumJerk = 4096 * scale;
    return profile;
}
inline MovementController
nativeController(Vec3 position, Vec3 desired, float scale, const AgentSettings& body) {
    const auto profile = nativeProfile(scale, body);
    MovementControllerSettings tracking;
    tracking.maximumPredictionSteps =
        0; // Explicit fixture policy; joint forecast is separately owned.
    Path path;
    const auto direction = desired == Vec3{} ? Vec3{1, 0, 0} : desired.normalized();
    path.points = {{position}, {position + direction * (8 * scale)}};
    MovementController controller{profile, tracking};
    requireInputs(
        controller.setMotionPlan(MotionPlan::buildConstrained(std::move(path),
                                                              std::make_shared<BoxSupport>(scale),
                                                              profile.radius,
                                                              tracking.motionPlan)),
        "native tracker retains its independently checked support and configured limits");
    return controller;
}
inline JointResponse jointResponse(const CapturedFrame& initial,
                                   const CapturedFrame& predicted,
                                   const std::array<Vec3, bodyCount>& previous,
                                   const JourneyInputs& input,
                                   const VelocityControlMap& map,
                                   Vec3 gravity,
                                   std::size_t i) {
    JointResponse response;
    response.interval = interval;
    response.gravity = gravity;
    response.observed.motion.state.transform.translation = initial.positions[i];
    response.observed.motion.state.linearVelocity = initial.velocities[i];
    response.observed.observedAcceleration = (initial.velocities[i] - previous[i]) / interval;
    const auto control = map.controlFor(input.desired[i]);
    requireInputs(control && map.request(*control) == input.desired[i],
                  "frozen joint controls remain exactly representable");
    response.observed.control = *control;
    response.next = response.observed;
    response.next.motion.state.transform.translation = predicted.positions[i];
    response.next.motion.state.linearVelocity = predicted.velocities[i];
    response.next.observedAcceleration =
        (predicted.velocities[i] - initial.velocities[i]) / interval;
    response.next.motion.linearAcceleration = response.next.observedAcceleration;
    return response;
}
inline bool sameProgress(const MovementController& a, const MovementController& b) {
    const auto x = a.progress(), y = b.progress();
    return x.status == y.status && x.secondsWithoutProgress == y.secondsWithoutProgress
           && x.referenceRemainingDistance == y.referenceRemainingDistance
           && x.pathPointIndex == y.pathPointIndex;
}
struct NativeOutcome {
    NavigationDrivenStatus native{NavigationDrivenStatus::advanced};
    std::optional<PhysicsBranchFailure> source;
    bool permission{}, applied{};
    std::size_t member{}, prepared{}, published{};
};
// Synchronous fixture composition of existing native owners, not a Service or
// alternate navigation algorithm. All controllers/source remain exclusive.
// Stage every body under outer tracking checkpoints; no output/commit before
// every native member and the final physical source/permission gate succeeds.
// The nonthrowing publication callback commits all tracking before the sole
// live Update. A later physical exception/error does not undo that publication
// or assert physics rollback. No candidate invokes a live body during prediction.
inline NativeOutcome admitJoint(CapturedScene& capture,
                                JoltPhysicsContext& context,
                                const CapturedFrame& initial,
                                const CapturedFrame& predicted,
                                const std::array<Vec3, bodyCount>& previous,
                                const JourneyInputs& input,
                                std::array<MovementController, bodyCount>& controllers,
                                std::array<NavigationDrivenMovement, bodyCount>& output,
                                float time,
                                float scale,
                                int category) {
    NativeOutcome outcome;
    std::array<std::optional<motion_detail::ControllerStepTransaction>, bodyCount> transactions;
    std::array<NavigationDrivenMovement, bodyCount> staged;
    NavigationDrivenSettings settings;
    settings.environment.gravity = context.actuationObservation()->worldGravity;
    const VelocityControlMap map{
        {{Vec3{4 * scale, 0, 0}, {}, Vec3{0, 4 * scale, 0}, {}, {}, {}, Vec3{0, 0, 4 * scale}}}};
    for (std::size_t i = 0; i < bodyCount; ++i) {
        transactions[i].emplace(controllers[i]);
        auto response = jointResponse(
            initial, predicted, previous, input, map, settings.environment.gravity, i);
        // Deliberately corrupted last-member proposals test native admission;
        // they are never treated as the physically certified response or applied.
        if (i + 1 == bodyCount && category == 1)
            response.next.motion.state.linearVelocity = {3 * scale, 0, 0};
        if (i + 1 == bodyCount && category == 2)
            response.next.motion.state.transform.translation = {100 * scale, 0, 0};
        std::optional<NavigationDrivenStepOrigin> origin;
        staged[i] = motion_detail::prepareDrivenResponse(
            controllers[i], settings, response.observed, interval, 1, response, origin);
        ++outcome.prepared;
        if (!staged[i].movement.valid) {
            requireInputs(!origin, "refused native response has no computational origin");
            outcome.native = staged[i].status;
            outcome.member = i;
            return outcome;
        }
        requireInputs(origin == NavigationDrivenStepOrigin::model,
                      "joint response keeps model provenance without parking");
    }
    if (category == 3)
        requireInputs(context.allowSleeping(true),
                      "host invalidates source after all native bodies prepared");
    static_assert(std::is_nothrow_copy_assignable_v<NavigationDrivenMovement>);
    const auto publish = [&]() noexcept {
        for (std::size_t i = 0; i < bodyCount; ++i) {
            output[i] = staged[i];
            transactions[i]->commit();
        }
        outcome.published = bodyCount;
    };
    const auto result = capture.applySource(context,
                                            time,
                                            category == 4 ? PhysicsApplicationPermission::denied
                                                          : PhysicsApplicationPermission::permitted,
                                            publish);
    if (const auto* failure = std::get_if<PhysicsBranchFailure>(&result))
        outcome.source = *failure;
    else if (const auto* refusal = std::get_if<PhysicsApplicationRefusal>(&result)) {
        requireInputs(*refusal == PhysicsApplicationRefusal::permissionDenied,
                      "original host permission cause retained");
        outcome.permission = true;
    } else
        outcome.applied = std::get<PhysicsStepResult>(result).succeeded();
    return outcome;
}
inline void nativeContract(CapturedScene& capture,
                           JoltPhysicsContext& context,
                           const std::array<JPH::BodyID, bodyCount>& ids,
                           const std::array<Vec3, bodyCount>& previous,
                           const JourneyInputs& input,
                           float time,
                           float scale,
                           int category,
                           std::size_t variant) {
    const auto initial = capturedFrame(context, ids);
    const auto predicted = capture.predict();
    requireInputs(sameCapturedFrame(capturedFrame(context, ids), initial),
                  "joint prediction mutates only its closed worker");
    const auto body = JoltPhysicsContextTestAccess::inputs(context).agent;
    std::array controllers{nativeController(initial.positions[0], input.desired[0], scale, body),
                           nativeController(initial.positions[1], input.desired[1], scale, body),
                           nativeController(initial.positions[2], input.desired[2], scale, body)};
    const std::array pristine{
        nativeController(initial.positions[0], input.desired[0], scale, body),
        nativeController(initial.positions[1], input.desired[1], scale, body),
        nativeController(initial.positions[2], input.desired[2], scale, body)};
    std::array<NavigationDrivenMovement, bodyCount> output;
    const auto result = admitJoint(capture,
                                   context,
                                   initial,
                                   predicted,
                                   previous,
                                   input,
                                   controllers,
                                   output,
                                   time,
                                   scale,
                                   category);
    const bool accepted = category == 0;
    requireInputs(result.applied == accepted && result.published == (accepted ? bodyCount : 0),
                  "whole native candidate publishes or refuses without a prefix");
    if (category == 1)
        requireInputs(result.member + 1 == bodyCount
                          && result.native == NavigationDrivenStatus::commandRejected,
                      "last response violates native dynamics");
    if (category == 2)
        requireInputs(result.member + 1 == bodyCount
                          && result.native == NavigationDrivenStatus::supportRejected,
                      "last response violates retained swept support");
    if (category == 3)
        requireInputs(result.source == PhysicsBranchFailure::staleSource,
                      "late scene mutation refuses before native publication and physical writes");
    if (category == 4)
        requireInputs(result.permission,
                      "host permission precedes native publication and physical writes");
    for (std::size_t i = 0; i < bodyCount; ++i) {
        if (!accepted)
            requireInputs(!output[i].movement.valid && sameProgress(controllers[i], pristine[i]),
                          "every provisional native tracker restored after cohort refusal");
        else
            requireInputs(output[i].movement.valid
                              && output[i].next.motion.state.transform.translation
                                     == predicted.positions[i],
                          "published native body matches the same joint prediction");
    }
    requireInputs(
        sameCapturedFrame(capturedFrame(context, ids), accepted ? predicted : initial),
        "actual shared response matches prediction; refusals preserve every observed body");
    std::cout << "cohort_native_response category=" << category << " variant=" << variant
              << " bodies=3 prepared=" << result.prepared << " published=" << result.published
              << " live_updates=" << (accepted ? 1 : 0) << " predicted_updates=1\n";
}
} // namespace rgn::test_lab::test::shared_scene
