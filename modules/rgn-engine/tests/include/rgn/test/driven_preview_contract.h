#pragma once

#include <rgn/motion/control/controller_intent_access.h>
#include <rgn/motion/control/preparation/driven_step.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/prediction/driven_preview.h>
#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/test/counted_motion_model.h>
#include <rgn/test/motion_plan_fixture.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_segment_query.h>

#include <array>
#include <cstddef>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string_view>

namespace rgn::test::driven_preview_contract {
using namespace motion_detail;
inline constexpr float interval = 1.F / 64;
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
inline void unchanged(const MovementController& current, const MovementController& before) {
    const auto a = current.progress(), b = before.progress();
    require(a.status == b.status && a.pathPointIndex == b.pathPointIndex
                && a.secondsWithoutProgress == b.secondsWithoutProgress
                && a.referenceRemainingDistance == b.referenceRemainingDistance,
            "preview/failed preparation restores original tracking");
}
inline bool sameObservation(const NavigationDrivenState& a, const NavigationDrivenState& b) {
    return a.motion.state.transform == b.motion.state.transform
           && a.motion.state.linearVelocity == b.motion.state.linearVelocity
           && a.motion.state.angularVelocity == b.motion.state.angularVelocity
           && a.motion.state.engineSpeedRadians == b.motion.state.engineSpeedRadians
           && a.motion.state.gear == b.motion.state.gear
           && a.observedAcceleration == b.observedAcceleration
           && a.control.throttle == b.control.throttle && a.control.steering == b.control.steering;
}
inline MovementController owner(const MovementController& route, std::size_t steps) {
    MovementControllerSettings settings;
    settings.predictionSteps(steps);
    MovementController result{route.agent(), settings};
    require(result.setMotionPlan(requiredMotionPlan(route)), "shared immutable fixture plan");
    return result;
}
enum class Ending {
    complete,
    refused,
    parked,
    deferred,
    throws,
    overflow
};
struct Failure {};
// Independent deterministic protocol fixture. It records every real callback
// debit separately, even when no result can be returned after a throw/overflow.
struct Script {
    NavigationDrivenState expected;
    Ending ending{Ending::complete};
    std::size_t calls{};
    std::array<std::size_t, 3> charges{};
    DrivenStepPreparation operator()(MovementController& controller,
                                     const NavigationDrivenState& state) {
        require(sameObservation(state, expected),
                "each callback receives the preceding accepted state");
        ++calls;
        const auto intent =
            ControllerIntentAccess::follow(controller, state.movementState(), interval, false);
        require(intent.valid, "script borrows a real geometric intent");
        ControllerIntentAccess::record(controller, state.movementState(), intent, interval);
        DrivenStepPreparation result;
        auto& movement = result.movement;
        movement.movement = intent;
        movement.status = NavigationDrivenStatus::advanced;
        movement.next = state;
        movement.next.motion.state.transform.translation +=
            state.motion.state.linearVelocity * interval;
        movement.next.control.throttle = float(calls) / 8;
        movement.next.control.steering = -float(calls) / 16;
        movement.modelSteps = ending == Ending::overflow
                                  ? (calls == 1 ? std::numeric_limits<std::size_t>::max() : 1)
                                  : 3;
        if (calls == 2 && (ending == Ending::parked || ending == Ending::deferred))
            movement.modelSteps = 0;
        charges.at(calls - 1) = movement.modelSteps;
        if (calls == 2) {
            if (ending == Ending::throws)
                throw Failure{};
            if (ending == Ending::refused) {
                movement.movement.valid = false;
                movement.status = NavigationDrivenStatus::supportRejected;
            }
            if (ending == Ending::parked)
                movement.status = NavigationDrivenStatus::parked;
            if (ending == Ending::deferred) {
                result.deferredIntent = intent;
                movement.movement = {};
            }
        }
        expected = movement.next;
        return result;
    }
};
// Second producer: the real actuator fitting and swept-support pipeline.
struct Native {
    const IMotionDriverRollout& rollout;
    const NavigationDrivenSettings& settings;
    NavigationDrivenState expected;
    std::size_t calls{}, charged{};
    DrivenStepPreparation operator()(MovementController& controller,
                                     const NavigationDrivenState& state) {
        require(sameObservation(state, expected),
                "native producer receives its own preceding result");
        ++calls;
        auto result = prepareDrivenStep(
            controller, rollout, settings, state, interval, false, nullptr, nullptr);
        require(result.movement.movement.valid, "native fixture remains dynamically supported");
        charged += result.movement.modelSteps;
        expected = result.movement.next;
        return result;
    }
};
inline NavigationDrivenSettings dynamics() {
    NavigationDrivenSettings result;
    result.parkingEnabled = false;
    result.driver.horizon = interval;
    result.driver.predictionSteps = 1;
    result.driver.sweeps = 1;
    result.driver.orientationWeight = result.driver.angularVelocityWeight = 0;
    return result;
}
inline void boundedProducers(const MovementController& route, const NavigationDrivenState& state) {
    for (auto count : std::array<std::size_t, 3>{0, 1, 3}) {
        auto scripted = owner(route, count), native = owner(route, count);
        const auto beforeScript = snapshotMotionController(scripted),
                   beforeNative = snapshotMotionController(native);
        require(beforeScript && beforeNative, "own original controller observations");
        Script script{state};
        const auto a = previewDrivenPrefix(scripted, state, script);
        GroundVehicleMotionModel model;
        CountedMotionModel counted{model};
        const StatelessMotionDriverRollout rollout{counted};
        const auto settings = dynamics();
        Native actual{rollout, settings, state};
        const auto b = previewDrivenPrefix(native, state, actual);
        require(a.status == DrivenPreviewStatus::prefixComplete && a.modelSteps == 3 * count
                    && script.calls == count && b.status == DrivenPreviewStatus::prefixComplete
                    && actual.calls == count && actual.charged == b.modelSteps
                    && counted.calls() == b.modelSteps,
                "both producers obey configured zero/one/three-step bounds and actual work");
        unchanged(scripted, *beforeScript);
        unchanged(native, *beforeNative);
    }
}
inline void exitsAndErrors(const MovementController& route, const NavigationDrivenState& state) {
    for (auto ending :
         {Ending::refused, Ending::parked, Ending::deferred, Ending::throws, Ending::overflow}) {
        auto controller = owner(route, 3);
        const auto before = snapshotMotionController(controller);
        Script source{state, ending};
        bool failed{};
        try {
            const auto result = previewDrivenPrefix(controller, state, source);
            const auto expected = ending == Ending::refused  ? DrivenPreviewStatus::refused
                                  : ending == Ending::parked ? DrivenPreviewStatus::parked
                                                             : DrivenPreviewStatus::deferred;
            require(result.status == expected
                        && result.modelSteps == (ending == Ending::refused ? 6U : 3U),
                    "completed refusal includes work; parking/defer stop at their own boundary");
            require(ending == Ending::refused
                        ? result.refusal == NavigationDrivenStatus::supportRejected
                        : !result.refusal,
                    "forecast preserves its own typed refusal without inventing one at another "
                    "boundary");
        } catch (const Failure&) {
            failed = ending == Ending::throws;
        } catch (const std::overflow_error&) {
            failed = ending == Ending::overflow;
        }
        require(before && source.calls == 2
                    && (failed == (ending == Ending::throws || ending == Ending::overflow))
                    && source.charges[1]
                           == (ending == Ending::overflow                               ? 1U
                               : ending == Ending::parked || ending == Ending::deferred ? 0U
                                                                                        : 3U),
                "exceptions preserve type/debits and cannot retry or cross the next boundary");
        unchanged(controller, *before);
    }
}
inline void composite(const MovementController& route, const NavigationDrivenState& state) {
    auto controller = owner(route, 3);
    const auto before = snapshotMotionController(controller);
    Script prefix{state, Ending::refused}, actual{state};
    std::optional<NavigationDrivenStepOrigin> origin = NavigationDrivenStepOrigin::hostParking;
    const auto result = preparePredictedDrivenMovement(
        controller,
        state,
        true,
        prefix,
        [&](MovementController& current,
            const NavigationDrivenState& source,
            bool anticipate,
            auto* selected) {
            require(before && anticipate && sameObservation(source, state),
                    "actual preparation uses original source after a forecast refusal");
            unchanged(current, *before);
            *selected = NavigationDrivenStepOrigin::model;
            return actual(current, source);
        },
        &origin);
    require(result.movement.movement.valid && result.movement.modelSteps == 9
                && origin == NavigationDrivenStepOrigin::model && prefix.calls == 2
                && actual.calls == 1,
            "one original-source preparation follows the bounded prediction with cumulative work");
    auto limited = owner(route, 1);
    const auto snapshot = snapshotMotionController(limited);
    Script maximum{state, Ending::overflow}, final{state};
    bool overflow{};
    try {
        static_cast<void>(preparePredictedDrivenMovement(
            limited,
            state,
            true,
            maximum,
            [&](auto& current, const auto& source, bool, auto* selected) {
                *selected = NavigationDrivenStepOrigin::model;
                return final(current, source);
            },
            &origin));
    } catch (const std::overflow_error&) {
        overflow = true;
    }
    require(overflow && !origin && maximum.calls == 1 && final.calls == 1 && final.charges[0] == 3
                && snapshot,
            "unrepresentable final work cannot publish tracking or origin or refund a callback");
    unchanged(limited, *snapshot);
}
inline void actualFailure(const MovementController& route, const NavigationDrivenState& state) {
    for (bool throws : {false, true}) {
        auto controller = owner(route, 3);
        const auto before = snapshotMotionController(controller);
        Script unused{state}, actual{state};
        std::optional<NavigationDrivenStepOrigin> origin = NavigationDrivenStepOrigin::hostParking;
        bool caught{};
        try {
            static_cast<void>(preparePredictedDrivenMovement(
                controller,
                state,
                false,
                unused,
                [&](auto& current, const auto& source, bool anticipate, auto* selected) {
                    require(!anticipate, "disabled forecast cannot invent anticipation");
                    auto result = actual(current, source);
                    if (throws) {
                        *selected = NavigationDrivenStepOrigin::model;
                        throw Failure{};
                    }
                    return result; // Missing origin must refuse, never infer an actuator owner.
                },
                &origin));
        } catch (const Failure&) {
            caught = throws;
        } catch (const std::logic_error&) {
            caught = !throws;
        }
        require(caught && !origin && unused.calls == 0 && actual.calls == 1 && before,
                "actual exceptions and missing provenance preserve rollback/debits without retry");
        unchanged(controller, *before);
    }
}
inline void preflight(const MovementController& route, NavigationDrivenState state) {
    GroundVehicleMotionModel model;
    CountedMotionModel counted{model};
    const StatelessMotionDriverRollout rollout{counted};
    auto controller = owner(route, 3);
    const auto settings = dynamics();
    state.motion.state.transform.translation = {
        100, 0, 0}; // Finite displaced observation outside support.
    require(requiresDrivenPreview(controller, rollout, settings, state, interval),
            "unsafe coast requests the existing bounded preview");
    auto disabled = owner(route, 0);
    require(!requiresDrivenPreview(disabled, rollout, settings, state, interval)
                && !requiresDrivenPreview(controller, rollout, settings, state, 0)
                && !requiresDrivenPreview(
                    controller, rollout, settings, state, std::numeric_limits<float>::quiet_NaN()),
            "disabled/invalid scopes invoke no preparation or model integration");
    MovementControllerSettings unsupported;
    unsupported.predictionSteps(3).prediction(MovementPredictionMode::brakingPrefix);
    MovementController incompatible{route.agent(), unsupported};
    require(incompatible.setMotionPlan(requiredMotionPlan(route))
                && !requiresDrivenPreview(incompatible, rollout, settings, state, interval),
            "capability comes from the native policy contract without a consumer allowlist");
    auto invalid = settings;
    invalid.driver.sweeps = 0;
    require(!requiresDrivenPreview(controller, rollout, invalid, state, interval),
            "invalid producer settings cannot request preview");
    state.motion.state.linearVelocity.x = std::numeric_limits<float>::quiet_NaN();
    require(!requiresDrivenPreview(controller, rollout, settings, state, interval)
                && counted.calls() == 0,
            "invalid observation/preflight never invokes the model");
}
class PrefixSupport final : public TrajectoryConstraint {
public:
    Vec3 direction;
    float scale;
    std::optional<float> room;
    bool failRoom{};
    mutable std::size_t roomQueries{};
    PrefixSupport(Vec3 axis, float size) : direction(axis), scale(size) {}
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 1, 1};
    }
    bool contains(Vec3 point) const override {
        return permitsSegment(point, point, 0);
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        const auto inside = [&](Vec3 p) {
            const float along = dot(p, direction);
            return along + radius <= .05F * scale && along - radius >= -2 * scale;
        };
        return validTrajectorySegmentInput(a, b, radius) && inside(a) && inside(b);
    }
    float preferredRoom(Vec3 point, float radius, float horizon) const override {
        ++roomQueries;
        if (failRoom)
            throw Failure{};
        return room ? *room : TrajectoryConstraint::preferredRoom(point, radius, horizon);
    }
};
class PassiveModel final : public INavigationMotionModel {
public:
    Vec3 escape;
    explicit PassiveModel(Vec3 displacement = {}) : escape(displacement) {}
    std::string_view name() const noexcept override {
        return "passive-preview-fixture";
    }
    bool valid() const noexcept override {
        return true;
    }
    NavigationMotionStep step(const NavigationMotionState& state,
                              const NavigationMotionControl&,
                              const NavigationMotionEnvironment&,
                              float dt) const override {
        NavigationMotionStep result;
        result.state = state;
        result.state.transform.translation += state.linearVelocity * dt + escape;
        return result;
    }
};
class DeferredBrake final : public IDrivenIntentSelection {
public:
    mutable std::optional<MovementCommand> intent;
    DrivenIntentSelection select(const MovementCommand& command) const override {
        intent = command;
        return DrivenIntentSelection::deferBody;
    }
};
inline void lateralPreflight(MovementController& cursor,
                             const IMotionDriverRollout& rollout,
                             const NavigationDrivenSettings& settings,
                             NavigationDrivenState state,
                             PrefixSupport& support,
                             Vec3 axis,
                             float scale) {
    const auto side = cross(Vec3{0, 0, 1}, axis);
    state.motion.state.linearVelocity = side * (.5F * scale);
    require(requiredMotionPlan(cursor).constraint()->permitsSegment(
                state.motion.state.transform.translation,
                state.motion.state.transform.translation + side * scale,
                requiredMotionPlan(cursor).clearanceRadius()),
            "tangential coast is safe beside the retained boundary");
    require(requiresDrivenPreview(cursor, rollout, settings, state, interval),
            "lateral room must request a forecast before a later heading change");
    const auto before = snapshotMotionController(cursor);
    require(before.has_value(), "hint preflight owns its unchanged tracking witness");
    for (float hint : {0.F,
                       -scale,
                       std::numeric_limits<float>::quiet_NaN(),
                       std::numeric_limits<float>::infinity()}) {
        support.room = hint;
        require(requiresDrivenPreview(cursor, rollout, settings, state, interval),
                "short or invalid hints request prediction, never grant unsafe motion");
    }
    support.room = 2 * scale;
    require(!requiresDrivenPreview(cursor, rollout, settings, state, interval),
            "ample room retains the cheap safe-coast shortcut");
    support.room = 0;
    auto resting = state;
    resting.motion.state.linearVelocity = {};
    require(!requiresDrivenPreview(cursor, rollout, settings, resting, interval),
            "zero room at rest cannot force a permanent speculative brake loop");
    support.failRoom = true;
    bool threw{};
    try {
        static_cast<void>(requiresDrivenPreview(cursor, rollout, settings, state, interval));
    } catch (const Failure&) {
        threw = true;
    }
    const auto queries = support.roomQueries;
    const auto disabled = owner(cursor, 0);
    require(threw && !requiresDrivenPreview(disabled, rollout, settings, state, interval)
                && !requiresDrivenPreview(cursor, rollout, settings, state, 0)
                && support.roomQueries == queries,
            "hint exceptions propagate; disabled/invalid preflight cannot query the provider");
    support.failRoom = false;
    support.room.reset();
    unchanged(cursor, *before);
}
inline void refusedPrefix(float scale, float sign, bool turn, SmoothingMode mode, bool fitted) {
    const Vec3 axis = turn ? Vec3{0, sign, 0} : Vec3{sign, 0, 0};
    NavigationAgentProfile profile;
    profile.radius = .001F * scale;
    profile.height = .002F * scale;
    profile.maximumSpeed = 2 * scale;
    profile.maximumAcceleration = profile.maximumDeceleration = 8 * scale;
    profile.maximumJerk = 64 * scale;
    static_cast<void>(profile.domains.allow(navigation_domains::volume));
    MovementControllerSettings tracking;
    tracking.predictionSteps(3);
    tracking.waypointTolerance = tracking.arrivalTolerance = .01F * scale;
    tracking.lookAheadDistance = tracking.slowdownDistance = .25F * scale;
    MovementController cursor{profile, tracking};
    Path path;
    path.points = {PathPoint{{}}, PathPoint{-axis * scale}};
    for (auto& p : path.points) {
        p.direction = p.facingDirection = -axis;
        p.recommendedSpeed = scale;
        p.clearance = scale;
    }
    MotionPlanSettings planSettings;
    planSettings.smoothing.mode = mode;
    const auto support = std::make_shared<PrefixSupport>(axis, scale);
    require(cursor.setMotionPlan(
                MotionPlan::buildConstrained(path, support, profile.radius, planSettings))
                && cursor.hasTrajectory() == fitted,
            "fixture retains the explicitly selected discrete or fitted representation");
    const auto before = snapshotMotionController(cursor);
    require(before.has_value(), "retained controller checkpoint admitted");
    NavigationDrivenState state;
    state.motion.state.transform.forward = -axis;
    state.motion.state.linearVelocity = axis * (.5F * scale);
    const PassiveModel model;
    CountedMotionModel counted{model};
    const StatelessMotionDriverRollout rollout{counted};
    const auto settings = dynamics();
    require(requiresDrivenPreview(cursor, rollout, settings, state, interval),
            "unsafe coast requests the configured driven prefix for either representation");
    DeferredBrake selection;
    std::optional<NavigationDrivenStepOrigin> origin{NavigationDrivenStepOrigin::hostParking};
    const auto deferred =
        prepareDrivenStep(cursor, rollout, settings, state, interval, true, &origin, &selection);
    require(deferred.deferredIntent && selection.intent && !origin && counted.calls() == 0
                && selection.intent->desiredVelocity == Vec3{} && !selection.intent->reachedPathEnd
                && selection.intent->remainingDistance > 0,
            "forecast refusal selects a transient stop intent before fitting, never arrival");
    unchanged(cursor, *before);
    const auto candidate =
        prepareDrivenStep(cursor, rollout, settings, state, interval, true, &origin, nullptr);
    require(candidate.movement.movement.valid && origin == NavigationDrivenStepOrigin::model
                && candidate.movement.next.motion.state.linearVelocity
                       == state.motion.state.linearVelocity
                && !candidate.movement.movement.reachedPathEnd && !cursor.isBraking()
                && candidate.movement.modelSteps == counted.calls(),
            "unresponsive physics remains moving; transient intent cannot park or change mode");
    const auto accepted = snapshotMotionController(cursor);
    const PassiveModel escaping{axis * scale};
    CountedMotionModel escapeCount{escaping};
    const StatelessMotionDriverRollout rejected{escapeCount};
    origin = NavigationDrivenStepOrigin::hostParking;
    const auto refusal =
        prepareDrivenStep(cursor, rejected, settings, state, interval, true, &origin, nullptr);
    require(!refusal.movement.movement.valid && !origin && escapeCount.calls() > 0
                && refusal.movement.status == NavigationDrivenStatus::supportRejected && accepted,
            "transient braking still passes the independent swept-support and native gates");
    unchanged(cursor, *accepted);
    auto safe = state;
    safe.motion.state.transform.translation = -axis * scale;
    const auto disabled = owner(cursor, 0);
    require(!requiresDrivenPreview(cursor, rollout, settings, safe, interval)
                && !requiresDrivenPreview(disabled, rollout, settings, state, interval)
                && !requiresDrivenPreview(cursor, rollout, settings, state, 0)
                && state.motion.state.transform.translation == Vec3{},
            "safe/disabled/invalid preview retains the original scope and immutable observation");
    const auto modelWork = counted.calls();
    lateralPreflight(cursor, rollout, settings, state, *support, axis, scale);
    require(counted.calls() == modelWork, "room hints never integrate a model");
}
template <class MakeController>
void run(MakeController&& make) {
    for (float scale : {.5F, 1.F, 2.F})
        for (float sign : {-1.F, 1.F}) {
            const Vec3 start{-3 * sign * scale, .125F * scale, 0};
            const auto route = make(start, {-start.x, start.y, 0});
            NavigationDrivenState state;
            state.motion.state.transform.translation = start;
            state.motion.state.transform.forward = {sign, 0, 0};
            state.motion.state.linearVelocity = {.25F * sign * scale, 0, 0};
            boundedProducers(route, state);
            exitsAndErrors(route, state);
            composite(route, state);
            actualFailure(route, state);
            preflight(route, state);
        }
    std::cout << "driven_preview variants=6 categories=5 producers=2\n";
    for (float scale : {.5F, 1.F, 2.F})
        for (float sign : {-1.F, 1.F})
            for (bool turn : {false, true})
                refusedPrefix(scale, sign, turn, SmoothingMode::linear, false);
    std::cout << "driven_discrete variants=12 categories=5\n";
    for (auto mode : {SmoothingMode::cubicHermite,
                      SmoothingMode::coordinateSearchPolyline,
                      SmoothingMode::gradientDescentPolyline,
                      SmoothingMode::gradientDescentNaturalSpline})
        for (float scale : {.5F, 1.F, 2.F})
            for (float sign : {-1.F, 1.F})
                for (bool turn : {false, true})
                    refusedPrefix(scale, sign, turn, mode, true);
    std::cout << "driven_retained_prefix variants=48 categories=5\n";
}
} // namespace rgn::test::driven_preview_contract
