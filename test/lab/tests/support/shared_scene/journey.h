#pragma once

#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/execution/service_update.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/scenario.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <sstream>
#include <utility>
#include <variant>

#include "../../../src/physics/application.h"
#include "../../../src/physics/context.h"
#include "../../../src/physics/jolt_context.h"
#include "../../../src/physics/motion_cohort_driver_rollout.h"
#include "../../../src/physics/velocity_control_map.h"
#include "../jolt_context_access.h"
#include "../world_inputs_contract.h"
#include "capture.h"
#include "providers.h"
#include "service.h"

// Jolt's prelude precedes narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Physics/Body/BodyID.h>

namespace rgn::test_lab::test::shared_scene {
enum class JourneyFault {
    none,
    permission,
    source
};
enum class JourneyFinish {
    arrived,
    nativeRefused,
    preparationRefused,
    physicalRefused,
    stepLimit
};
struct JourneyResult {
    JourneyFinish finish{JourneyFinish::stepLimit};
    std::size_t applied{}, predictions{}, claimed{}, contacts{}, members{};
    std::size_t work{}, lastTick{}, refusals{}, continuations{};
    int refusalKind{};
    int cause{};
    float goalError{}, speed{};
    bool velocityRefused{};
};
inline NavigationDrivenState journeyObservation(const CapturedFrame& frame,
                                                const std::array<Vec3, bodyCount>& previous,
                                                const NavigationMotionControl& control,
                                                std::size_t body,
                                                Vec3 anchorOffset) {
    NavigationDrivenState result;
    result.motion.state.transform.translation = frame.positions[body] - anchorOffset;
    result.motion.state.linearVelocity = frame.velocities[body];
    result.observedAcceleration = (frame.velocities[body] - previous[body]) / interval;
    result.control = control;
    return result;
}

// Private fixture adapter for one actual source/interval. Native owns intents
// and publication; the existing captured scene owns the one joint prediction
// and one application. All three physical bodies stay in that same solver even
// when only a subset has an active Service request. No route/driver is copied.
template <std::size_t N>
class JourneyAttempt final : public engine_detail::IServiceCohortPreparation,
                             public engine_detail::IServiceCohortAdmission {
public:
    JourneyAttempt(JoltPhysicsContext& context,
                   const std::array<JPH::BodyID, bodyCount>& ids,
                   const std::array<float, bodyCount>& masses,
                   const std::array<NavigationAgentHandle, N>& agents,
                   const std::array<std::size_t, N>& order,
                   const CapturedFrame& source,
                   PhysicsBranchWork& work,
                   float time,
                   float scale,
                   JourneyFault fault,
                   Vec3 anchorOffset)
        : context_(context), ids_(ids), masses_(masses), agents_(agents), order_(order),
          source_(source), work_(work), time_(time), fault_(fault), anchorOffset_(anchorOffset),
          map_{{{Vec3{4 * scale, 0, 0},
                 {},
                 Vec3{0, 4 * scale, 0},
                 {},
                 {},
                 {},
                 Vec3{0, 0, 4 * scale}}}} {}
    std::array<NavigationMotionControl, bodyCount> controls;
    CapturedFrame predicted;
    std::size_t preparations{}, publications{};
    std::size_t predictions{}, fits{}, reused{};
    std::array<double, N> velocityViolations{};
    std::optional<PhysicsApplicationResult<PhysicsStepResult>> result;
    bool prepare(std::span<const engine_detail::ServiceCohortIntent> intents,
                 float dt,
                 std::span<engine_detail::ServiceCohortResponse> responses) override {
        requireInputs(preparations++ == 0 && intents.size() == N && responses.size() == N
                          && dt == interval,
                      "one complete native-intent cohort before physical prediction");
        JourneyInputs input{
            {}, masses_, JoltPhysicsContextTestAccess::inputs(context_).agent.maximumAcceleration};
        for (std::size_t i = 0; i < N; ++i) {
            const auto body = order_[i];
            requireInputs(intents[i].agent == agents_[body] && intents[i].movement.valid,
                          "native intent remains associated with its physical body");
            const auto control = map_.controlForSpeedPreference(
                intents[i].movement.desiredVelocity,
                std::min(intents[i].movement.desiredSpeed, intents[i].profile.maximumSpeed));
            if (!control)
                return false;
            input.desired[body] = map_.request(*control);
            controls[body] = *control;
        }
        capture_ = CapturedScene::capture(context_, ids_, input, time_, work_);
        predicted = capture_->evaluate(input.desired);
        ++predictions;
        for (std::size_t i = 0; i < N; ++i) {
            const auto body = order_[i];
            const auto& intent = intents[i];
            if (motion_detail::permitsDrivenVelocity(intent.profile,
                                                     intent.observed.motion.state.linearVelocity,
                                                     intent.observed.observedAcceleration,
                                                     predicted.velocities[body],
                                                     dt))
                continue;
            const CohortMotionDriverSource driverSource{
                intent.observed.motion, intent.settings.environment.gravity, dt};
            PhysicsCohortMotionDriverRollout<bodyCount, NativeCohort> rollout{
                capture_->nativeBranch(), input.desired, map_, driverSource, body, anchorOffset_};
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
            requireInputs(fit.result.modelSteps == rollout.evaluationCount(),
                          "native work reports every actual joint fitting integration");
            predictions += rollout.evaluationCount();
            reused += rollout.reuseCount();
            controls[body] = fit.result.control;
            input.desired[body] = map_.request(fit.result.control);
            predicted = rollout.lastFrame();
        }
        requireInputs(sameCapturedFrame(capturedFrame(context_, ids_), source_),
                      "joint prediction never writes the live scene");
        for (std::size_t i = 0; i < N; ++i) {
            const auto body = order_[i];
            auto next = intents[i].observed;
            next.motion.state.transform.translation = predicted.positions[body] - anchorOffset_;
            next.motion.state.linearVelocity = predicted.velocities[body];
            next.observedAcceleration =
                (predicted.velocities[body] - source_.velocities[body]) / interval;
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
        requireInputs(capture_ != nullptr, "application belongs to its prepared captured source");
        if (fault_ == JourneyFault::source)
            requireInputs(context_.allowSleeping(false), "explicit late source invalidation");
        result = capture_->applySource(context_,
                                       time_,
                                       fault_ == JourneyFault::permission
                                           ? PhysicsApplicationPermission::denied
                                           : PhysicsApplicationPermission::permitted,
                                       [&]() noexcept {
                                           const bool published = publication.publish();
                                           publications += published ? 1U : 0U;
                                           return published;
                                       });
    }

private:
    JoltPhysicsContext& context_;
    const std::array<JPH::BodyID, bodyCount>& ids_;
    const std::array<float, bodyCount>& masses_;
    const std::array<NavigationAgentHandle, N>& agents_;
    const std::array<std::size_t, N>& order_;
    const CapturedFrame& source_;
    PhysicsBranchWork& work_;
    float time_;
    JourneyFault fault_;
    Vec3 anchorOffset_;
    VelocityControlMap map_;
    std::unique_ptr<CapturedScene> capture_;
};

inline void speedPreferenceContract(float scale, int category, std::size_t variant) {
    const VelocityControlMap map{
        {{Vec3{4 * scale, 0, 0}, {}, Vec3{0, 4 * scale, 0}, {}, {}, {}, Vec3{0, 0, 4 * scale}}}};
    Vec3 velocity{scale, scale * std::numeric_limits<float>::epsilon(), 0};
    if ((variant / 4) % 3 != 0)
        velocity = {velocity.z, velocity.x, velocity.y};
    if (variant >= 12)
        velocity = -velocity;
    const auto magnitude = [](Vec3 v) { return std::hypot(double(v.x), double(v.y), double(v.z)); };
    if (category == 0) {
        const auto raw = map.controlFor(velocity);
        const auto bounded = map.controlForSpeedPreference(velocity, scale);
        requireInputs(
            raw && map.request(*raw) == velocity && magnitude(velocity) > double(scale) && bounded
                && map.request(*bounded) != Vec3{}
                && map.request(*bounded) == velocity * std::nextafter(1.F, 0.F)
                && magnitude(map.request(*bounded)) <= double(scale),
            "rounded raw preference exceeds its speed, nearest inward scale keeps the bound");
    } else if (category == 1) {
        const Vec3 inside = velocity * .5F;
        const auto bounded = map.controlForSpeedPreference(inside, scale);
        requireInputs(bounded && map.request(*bounded) == inside,
                      "admissible preference remains exact");
    } else if (category == 2) {
        const auto zero = map.controlForSpeedPreference(velocity, 0);
        requireInputs(zero && map.request(*zero) == Vec3{},
                      "zero preference bound is explicit, not an actual stop");
    } else if (category == 3) {
        requireInputs(
            !map.controlForSpeedPreference(velocity, -scale)
                && !map.controlForSpeedPreference(velocity, std::numeric_limits<float>::infinity())
                && !map.controlForSpeedPreference(velocity,
                                                  std::numeric_limits<float>::quiet_NaN()),
            "invalid speed preferences never produce an actuator offer");
    } else {
        const VelocityControlMap singular{};
        requireInputs(!singular.controlForSpeedPreference(velocity, scale),
                      "singular physical actuator map remains unsupported without a fallback");
    }
    std::cout << "bounded_velocity_preference category=" << category << " variant=" << variant
              << " passed=1\n";
}
template <std::size_t N>
class ServiceJourney final {
public:
    static constexpr std::size_t maximumSteps = 256;
    ServiceJourney(JoltPhysicsContext& context,
                   const std::array<JPH::BodyID, bodyCount>& ids,
                   const std::array<float, bodyCount>& masses,
                   std::array<Vec3, bodyCount> previous,
                   float initialTime,
                   float scale,
                   Vec3 axis,
                   JourneyFault fault,
                   bool reverse,
                   const JourneyNavigation& navigation)
        : context_(context), ids_(ids), masses_(masses), previous_(previous), time_(initialTime),
          scale_(scale), anchorOffset_(navigation.anchorOffset), fault_(fault),
          memory_(std::make_shared<RetainedMemoryBudget>(4 * 1024 * 1024)), service_({}, memory_),
          work_(maximumSteps * 9 + 1) {
        requireInputs(context_.allowSleeping(true),
                      "explicit host sleep policy before every attempt");
        requireInputs(work_.admit(), "initial physical source properties charged");
        settings_.environment.gravity = context_.actuationObservation()->worldGravity;
        settings_.driver = navigation.driver;
        requireInputs(navigation.anchorOffset.finite() && navigation.provider
                          && navigation.provider->valid()
                          && service_.registerProvider(navigation.provider),
                      "journey retains the provider selected by fixture composition");
        const auto initial = capturedFrame(context_, ids_);
        start_ = initial.positions;
        Vec3 center;
        for (std::size_t i = 0; i < N; ++i)
            center += initial.positions[i] / static_cast<float>(N);
        MovementControllerSettings tracking;
        tracking.maximumPredictionSteps = 0;
        arrivalTolerance_ = tracking.effectiveArrivalTolerance();
        for (std::size_t i = 0; i < N; ++i) {
            order_[i] = reverse ? N - 1 - i : i;
            const auto agent = service_.registerAgent(navigation.profile, tracking);
            requireInputs(agent.has_value(), "journey Service owns every request");
            agents_[i] = *agent;
            const Vec3 spread = N == 1 ? Vec3{} : initial.positions[i] - center;
            const auto start = initial.positions[i] - anchorOffset_;
            const auto goal = start + axis + spread;
            requireInputs(service_.navigate(agents_[i], start, goal).has_value(),
                          "journey has an actual provider request");
            requireInputs(service_.status(agents_[i]).pathStatus == PathStatus::success,
                          "complete journey requires a full provider route");
            const auto plan = service_.motionPlan(agents_[i]);
            requireInputs(plan && !plan->path().points.empty(), "journey retains resolved goals");
            const auto leaf = plan->segment(0);
            const auto stamp = leaf ? leaf->constraintStamp() : std::nullopt;
            requireInputs(stamp && stamp->domain == navigation.provider->domain(),
                          "native support stamp belongs to the injected provider domain");
            goals_[i] = plan->path().points.back().position;
        }
    }
    JourneyResult run(int category, std::size_t variant) {
        requireInputs(ready_, "a refused journey needs an explicit host continuation command");
        ready_ = false;
        result_.members = N;
        category_ = category;
        variant_ = variant;
        while (tick_ < maximumSteps) {
            result_.lastTick = tick_++;
            if (!advance())
                break;
        }
        result_.work = work_.used();
        std::cout << "service_dynamic_journey category=" << category << " variant=" << variant
                  << " members=" << result_.members
                  << " finish=" << static_cast<int>(result_.finish)
                  << " applied=" << result_.applied << " predictions=" << result_.predictions
                  << " claimed=" << result_.claimed << " contacts=" << result_.contacts
                  << " tick=" << result_.lastTick << " work=" << result_.work
                  << " cause=" << result_.cause << " refusal_kind=" << result_.refusalKind
                  << " refusals=" << result_.refusals << " continuations=" << result_.continuations
                  << " goal_error=" << result_.goalError << " speed=" << result_.speed << '\n';
        return result_;
    }
    // Explicit fixture host command, never called by a refusal handler or Native.
    // Preserve Service/requests/controllers, physical state/time and cumulative
    // credits. A new attempt observes the current source and obtains its own
    // admission; neither the refused candidate nor an old grant is renewed.
    void authorizeContinuation() {
        requireInputs(!ready_ && result_.finish == JourneyFinish::physicalRefused
                          && fault_ != JourneyFault::none && result_.refusals == 1,
                      "only the host may explicitly continue this refused journey");
        fault_ = JourneyFault::none;
        ready_ = true;
        result_.finish = JourneyFinish::stepLimit;
        ++result_.continuations;
    }

private:
    struct Frame {
        CapturedFrame source;
        std::array<NavigationDrivenState, N> observed;
        std::array<NavigationServiceOutput, N> before, outputs;
    };
    bool advance() {
        requireInputs(work_.admit(), "whole current cohort observed before intent preparation");
        Frame frame;
        frame.source = capturedFrame(context_, ids_);
        for (std::size_t i = 0; i < N; ++i) {
            frame.observed[i] =
                journeyObservation(frame.source, previous_, controls_[i], i, anchorOffset_);
            frame.before[i] = service_.status(agents_[i]);
            frame.outputs[i].message = "unpublished journey";
        }
        const auto requests = requestInputs(frame.observed);
        const bool moving = distance(frame.source.positions[0], start_[0]) >= scale_ / 2;
        JourneyAttempt<N> attempt{context_,
                                  ids_,
                                  masses_,
                                  agents_,
                                  order_,
                                  frame.source,
                                  work_,
                                  time_,
                                  scale_,
                                  moving ? fault_ : JourneyFault::none,
                                  anchorOffset_};
        const auto update = engine_detail::ServiceUpdate::updateAll(
            service_, requests, interval, frame.outputs, attempt, attempt);
        result_.predictions += attempt.predictions;
        if (attempt.fits)
            std::cout << "service_journey_fit category=" << category_ << " variant=" << variant_
                      << " tick=" << result_.lastTick << " fits=" << attempt.fits
                      << " predictions=" << attempt.predictions << " reused=" << attempt.reused
                      << " work=" << work_.used() << '\n';
        if (update.status != engine_detail::ServiceCohortStatus::published) {
            refused(frame, attempt, update);
            return false;
        }
        return applied(frame, attempt);
    }
    void refused(const Frame& frame,
                 const JourneyAttempt<N>& attempt,
                 const engine_detail::ServiceCohortResult& update) {
        result_.finish = update.status == engine_detail::ServiceCohortStatus::preparationRefused
                             ? JourneyFinish::preparationRefused
                         : update.status == engine_detail::ServiceCohortStatus::admissionRefused
                             ? JourneyFinish::physicalRefused
                             : JourneyFinish::nativeRefused;
        result_.cause =
            update.driven ? static_cast<int>(*update.driven) : static_cast<int>(update.cause);
        requireInputs(attempt.publications == 0
                          && sameCapturedFrame(capturedFrame(context_, ids_), frame.source),
                      "refused frame retains physical facts without instantaneous stop");
        for (std::size_t i = 0; i < N; ++i)
            requireInputs(!completions_[i]
                              && sameStatus(service_.status(agents_[i]), frame.before[i])
                              && !frame.outputs[i].movement.valid
                              && frame.outputs[i].message == "unpublished journey",
                          "refusal publishes no native state, receipt or output prefix");
        if (update.driven == NavigationDrivenStatus::commandRejected) {
            requireInputs(update.member && attempt.velocityViolations[*update.member] > 0,
                          "native command refusal retains an actually violated velocity contract");
            result_.velocityRefused = true;
            std::ostringstream diagnostic;
            diagnostic.precision(std::numeric_limits<double>::max_digits10);
            const auto member = *update.member;
            const auto body = order_[member];
            const auto velocity = attempt.predicted.velocities[body];
            diagnostic << "service_journey_limits category=" << category_ << " variant=" << variant_
                       << " member=" << member << " body=" << body
                       << " violation=" << attempt.velocityViolations[member] << " speed="
                       << std::hypot(double(velocity.x), double(velocity.y), double(velocity.z))
                       << '\n';
            std::cout << diagnostic.str();
        }
        if (!attempt.result)
            return;
        if (const auto* value = std::get_if<PhysicsApplicationRefusal>(&*attempt.result)) {
            requireInputs(*value == PhysicsApplicationRefusal::permissionDenied,
                          "original permission refusal retained");
            result_.refusalKind = 1;
            result_.cause = static_cast<int>(*value);
        } else if (const auto* sourceFailure =
                       std::get_if<PhysicsBranchFailure>(&*attempt.result)) {
            requireInputs(*sourceFailure == PhysicsBranchFailure::staleSource,
                          "original source refusal retained");
            result_.refusalKind = 2;
            result_.cause = static_cast<int>(*sourceFailure);
        }
        ++result_.refusals;
        requireInputs(result_.speed > 0, "moving refused body retains its preceding velocity");
    }
    bool applied(Frame& frame, const JourneyAttempt<N>& attempt) {
        requireInputs(attempt.result && std::holds_alternative<PhysicsStepResult>(*attempt.result)
                          && std::get<PhysicsStepResult>(*attempt.result).succeeded(),
                      "published frame retains a successful actual application");
        ++result_.applied;
        requireInputs(work_.admit(), "actual whole-cohort read charged before every claim");
        const auto stamp = context_.sourceStamp();
        const auto actual = capturedFrame(context_, ids_);
        requireInputs(context_.currentSource(stamp) && sameCapturedFrame(actual, attempt.predicted),
                      "fresh shared actual response equals its one prediction exactly");
        for (const bool contact : actual.contacts)
            result_.contacts += contact ? 1U : 0U;
        previous_ = frame.source.velocities;
        controls_ = attempt.controls;
        time_ += interval;
        result_.goalError = result_.speed = 0;
        for (std::size_t i = 0; i < N; ++i) {
            frame.observed[i] =
                journeyObservation(actual, previous_, controls_[i], i, anchorOffset_);
            result_.goalError = std::max(result_.goalError,
                                         distance(actual.positions[i] - anchorOffset_, goals_[i]));
            result_.speed = std::max(result_.speed, actual.velocities[i].length());
            requireInputs(
                frame.outputs[order_[i]].request == frame.before[i].request
                    && frame.outputs[order_[i]].movement.valid && frame.outputs[order_[i]].driven
                    && frame.outputs[order_[i]].driven->next.motion.state.transform.translation
                           == actual.positions[i] - anchorOffset_,
                "request-bound publication belongs to the correct actually applied body");
        }
        for (std::size_t i = 0; i < N; ++i)
            std::cout << "service_journey_trace category=" << category_ << " variant=" << variant_
                      << " continuations=" << result_.continuations << " tick=" << result_.lastTick
                      << " body=" << i << " scale=" << scale_ << " x=" << actual.positions[i].x
                      << " y=" << actual.positions[i].y << " z=" << actual.positions[i].z
                      << " vx=" << actual.velocities[i].x << " vy=" << actual.velocities[i].y
                      << " vz=" << actual.velocities[i].z << " gx=" << goals_[i].x + anchorOffset_.x
                      << " gy=" << goals_[i].y + anchorOffset_.y
                      << " gz=" << goals_[i].z + anchorOffset_.z << '\n';
        return acknowledge(frame.observed);
    }
    bool acknowledge(const std::array<NavigationDrivenState, N>& observed) {
        const auto claims = claimInputs(observed);
        std::array<engine_detail::ServiceMovementAcknowledgement, N> outputs;
        const auto completion =
            engine_detail::ServiceUpdate::acknowledgeAll(service_, claims, outputs);
        requireInputs(completion.claimed,
                      "every actual cohort publication is claimed exactly once");
        ++result_.claimed;
        const bool arrived =
            completion.status == engine_detail::ServiceCompletionBatchStatus::accepted;
        for (std::size_t i = 0; i < N; ++i) {
            requireInputs(!completions_[i]
                              && service_.status(agents_[i]).state
                                     == (arrived ? NavigationServiceState::succeeded
                                                 : NavigationServiceState::followingPath),
                          "whole-cohort acknowledgement has no partial logical completion");
            if (arrived)
                requireInputs(
                    observed[i].motion.state.linearVelocity == Vec3{}
                        && observed[i].motion.state.angularVelocity == Vec3{}
                        && observed[i].observedAcceleration == Vec3{}
                        && distance(observed[i].motion.state.transform.translation, goals_[i])
                               <= arrivalTolerance_,
                    "logical arrival requires real rest and the configured resolved destination");
        }
        if (arrived) {
            result_.finish = JourneyFinish::arrived;
            result_.cause = 0;
            return false;
        }
        requireInputs(
            completion.status == engine_detail::ServiceCompletionBatchStatus::memberRefused
                && (completion.cause == engine_detail::ServiceCompletionStatus::unsettled
                    || completion.cause == engine_detail::ServiceCompletionStatus::incompleteRoute),
            "nonterminal observations retain their original refusal without fake arrival");
        result_.cause = static_cast<int>(completion.cause);
        return true;
    }
    std::array<engine_detail::ServiceCohortInput, N>
    requestInputs(std::array<NavigationDrivenState, N>& observed) {
        return [&]<std::size_t... I>(std::index_sequence<I...>) {
            return std::array<engine_detail::ServiceCohortInput, N>{
                engine_detail::ServiceCohortInput{agents_[order_[I]],
                                                  settings_,
                                                  observed[order_[I]],
                                                  completions_[order_[I]]}...};
        }(std::make_index_sequence<N>{});
    }
    std::array<engine_detail::ServiceMovementCompletionClaim, N>
    claimInputs(const std::array<NavigationDrivenState, N>& observed) {
        return [&]<std::size_t... I>(std::index_sequence<I...>) {
            return std::array<engine_detail::ServiceMovementCompletionClaim, N>{
                engine_detail::ServiceMovementCompletionClaim{completions_[order_[I]],
                                                              observed[order_[I]]}...};
        }(std::make_index_sequence<N>{});
    }
    JoltPhysicsContext& context_;
    const std::array<JPH::BodyID, bodyCount>& ids_;
    const std::array<float, bodyCount>& masses_;
    std::array<Vec3, bodyCount> previous_, start_;
    float time_, scale_, arrivalTolerance_{};
    Vec3 anchorOffset_;
    JourneyResult result_;
    std::size_t tick_{}, variant_{};
    int category_{};
    bool ready_{true};
    JourneyFault fault_;
    std::shared_ptr<RetainedMemoryBudget> memory_;
    NavigationService service_;
    PhysicsBranchWork work_;
    NavigationDrivenSettings settings_;
    std::array<NavigationAgentHandle, N> agents_;
    std::array<std::size_t, N> order_;
    std::array<Vec3, N> goals_;
    std::array<NavigationMotionControl, bodyCount> controls_;
    std::array<engine_detail::ServiceMovementCompletion, N> completions_;
};
template <std::size_t N>
JourneyResult
completeJourney(ServiceJourney<N>& journey, int category, std::size_t variant, JourneyFault fault) {
    auto result = journey.run(category, variant);
    if (fault != JourneyFault::none) {
        requireInputs(result.finish == JourneyFinish::physicalRefused && result.refusals == 1
                          && result.refusalKind == (fault == JourneyFault::permission ? 1 : 2)
                          && result.applied > 0 && result.speed > 0,
                      "expected typed mid-journey refusal preserves moving bodies and requests");
        const auto beforeWork = result.work;
        journey.authorizeContinuation();
        result = journey.run(category, variant);
        requireInputs(result.continuations == 1 && result.work > beforeWork,
                      "host continuation preserves cumulative work without renewal");
    }
    return result;
}
} // namespace rgn::test_lab::test::shared_scene
