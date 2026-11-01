#pragma once

#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/driven_step.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <iostream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <variant>

#include "../../src/physics/command_sequence.h"
#include "../../src/physics/context.h"
#include "../../src/physics/continuation.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_continuation.h"
#include "ground_step_admission.h"
#include "ground_terminal_candidate.h"
#include "ground_terminal_execution.h"
#include "ground_terminal_sequence.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::ground {
// The existing explicit terminal protocol owns complete stopping sequences.
// Select it from native ordered intent, never as a retry after a refused fit.
class TerminalIntentSelection final : public motion_detail::IDrivenIntentSelection {
public:
    [[nodiscard]] motion_detail::DrivenIntentSelection
    select(const MovementCommand& intent) const override {
        return intent.reachedPathEnd ? motion_detail::DrivenIntentSelection::deferBody
                                     : motion_detail::DrivenIntentSelection::prepareBody;
    }
};
// Owned composition of an immutable first request and a selectable stopping
// value. No World, source borrow or authority; changing control changes ONLY the
// tail. Same explicit interval, one extra structural prefix sample. O(V) copies
// and O(1) indexing/storage overhead; family's/backend costs remain separate.
template <physics_detail::PhysicsControlSequence Sequence>
struct GroundTrackingSequence {
    Vec3 first;
    Sequence tail;
    [[nodiscard]] bool valid() const {
        return first.finite() && tail.valid()
               && tail.size() < std::numeric_limits<std::size_t>::max();
    }
    [[nodiscard]] NavigationMotionControl control() const {
        return tail.control();
    }
    [[nodiscard]] GroundTrackingSequence withControl(NavigationMotionControl value) const {
        return {first, tail.withControl(value)};
    }
    [[nodiscard]] std::size_t size() const {
        return tail.size() + 1;
    }
    [[nodiscard]] float interval() const {
        return tail.interval();
    }
    [[nodiscard]] Vec3 at(std::size_t i) const {
        return i == 0 ? first : tail.at(i - 1);
    }
};

enum class GroundTrackingChoice {
    tracking,
    deferred,
    stopping,
    refused
};
struct GroundTrackingPreparation {
    GroundTrackingChoice choice{GroundTrackingChoice::refused};
    motion_detail::DrivenStepPreparation step;
    physics_detail::PhysicsBranchFailure refusal{physics_detail::PhysicsBranchFailure::none};
    std::optional<physics_detail::PhysicsContinuationCertificate> continuation;
};
enum class GroundTrackingAdvance {
    continued,
    arrived,
    deferred,
    refused
};
struct GroundTrackingAdvanceResult {
    GroundTrackingAdvance status;
    bool reached;
};
// Owned stateless/value family factory. The host chooses its implementation;
// prototypes/configuration and captured v/a are explicit, and all resulting
// commands retain the common sequence/physical-certificate contracts.
template <class Family>
concept GroundStoppingFamily =
    std::copy_constructible<Family>
    && requires(
        const Family& family, PhysicsVelocitySequence prototype, Vec3 velocity, Vec3 acceleration) {
           requires(!std::is_reference_v<decltype(family(prototype, velocity, acceleration))>);
           requires physics_detail::PhysicsControlSequence<decltype(family(
               prototype, velocity, acceleration))>;
       };

// Refused publication did not apply physics; it is distinct from an applied
// frame that has not arrived. The caller must not acknowledge a refused frame.
enum class GroundTrackingApplication {
    refused,
    continued,
    arrived
};

// Consumer-sized synchronous host port. The host retains authority, source and
// configuration lifetimes; only acknowledged receipt facts update its progress.
template <class Journey>
concept GroundContinuationJourney = requires(Journey& journey,
                                             MovementController& cursor,
                                             physics_detail::PhysicsWorldAttempt& attempt,
                                             const physics_detail::VelocityControlMap& map,
                                             const PhysicsState& source,
                                             const NavigationDrivenMovement& movement,
                                             Vec3 goal,
                                             float time,
                                             std::size_t index) {
    {
        journey.prepareTracking(cursor, attempt, map, source, goal, index, index)
    } -> std::same_as<motion_detail::DrivenStepPreparation>;
    {
        journey.applyTracking(attempt, map, movement, source, time, goal)
    } -> std::same_as<GroundTrackingApplication>;
    {
        journey.terminalCandidate(cursor, attempt, map, goal, goal, index)
    } -> std::same_as<GroundTerminalCandidate<typename Journey::TerminalSequence>>;
    { journey.dynamics() } -> std::same_as<NavigationDrivenSettings>;
    { journey.work } -> std::same_as<physics_detail::PhysicsBranchWork&>;
    { journey.world } -> std::same_as<PhysicsWorld&>;
    { journey.previousVelocity } -> std::same_as<Vec3&>;
    { journey.control } -> std::same_as<NavigationMotionControl&>;
    { journey.elapsed } -> std::same_as<std::size_t&>;
    { journey.scenario.timeStep } -> std::convertible_to<float>;
    { journey.offset } -> std::convertible_to<Vec3>;
    { journey.stepAdmission } -> std::convertible_to<const IGroundStepAdmission*>;
    { journey.executeTerminal } -> std::convertible_to<bool>;
    { journey.terminalApproachSteps } -> std::convertible_to<std::size_t>;
    { journey.neutralPreviewSteps } -> std::convertible_to<std::size_t>;
};
enum class GroundArrivalStage {
    prepared,
    continued,
    refused
};

// Private fixed-world journey composition. The caller serializes the same
// World/profile/support and clock, owns the parent work/permission and performs
// the selected tracking apply. We own only proposed/acknowledged command values
// and the existing stopping executor. Preparation cannot advance World. Only an
// exact actual first receipt retains the proposed tail. Before every stop apply,
// its WHOLE suffix is independently checked against the newly captured source.
// A new tracking refusal explicitly selects that already owned continuation;
// fatal backend errors propagate. No retry, replan, source/credit renewal or
// instantaneous stop. Completion means observed rest, never arrival by itself.
// The host selects its family through sequence/purpose contracts. No dispatch
// on scene, mass, coordinates or mode identities is introduced here.
// N=explicit tail steps, E=existing bounded search calls: O(N) warm certificate,
// otherwise O(E*N) preparation; remaining stop O(N^2) conservative replay.
// O(V) retained values, no own heap/World/worker borrow. Backend, callbacks,
// allocations/reclamation and diagnostic stream costs remain separate. No CPU
// or global completeness claim. All work stays in the SAME cumulative ledger.
template <GroundStoppingFamily Family>
class GroundTrackingContinuation final {
    using Sequence = std::invoke_result_t<const Family&, PhysicsVelocitySequence, Vec3, Vec3>;
    using Prefix = GroundTrackingSequence<Sequence>;

public:
    explicit GroundTrackingContinuation(Family family) : family_(std::move(family)) {}
    template <GroundContinuationJourney Journey>
    [[nodiscard]] GroundTrackingAdvanceResult step(Journey& journey,
                                                   MovementController& cursor,
                                                   physics_detail::PhysicsWorldAttempt& attempt,
                                                   const physics_detail::VelocityControlMap& map,
                                                   const PhysicsState& source,
                                                   Vec3 requestedGoal,
                                                   Vec3 resolvedGoal,
                                                   float time,
                                                   std::size_t leg,
                                                   std::size_t tick,
                                                   std::size_t remaining) {
        const auto selected =
            journey.executeTerminal
                ? prepare(
                      journey, cursor, attempt, map, source, requestedGoal, leg, tick, remaining)
                : GroundTrackingPreparation{
                      GroundTrackingChoice::tracking,
                      journey.prepareTracking(
                          cursor, attempt, map, source, requestedGoal, leg, tick),
                      {},
                      std::nullopt};
        if (selected.choice == GroundTrackingChoice::stopping)
            return {advance(journey, cursor, attempt, source, remaining, leg, tick)
                        ? GroundTrackingAdvance::continued
                        : GroundTrackingAdvance::refused,
                    false};
        if (selected.choice == GroundTrackingChoice::deferred)
            return {GroundTrackingAdvance::deferred, true};
        const auto& candidate = selected.step.movement;
        if (selected.choice == GroundTrackingChoice::refused || !candidate.movement.valid)
            return {GroundTrackingAdvance::refused, false};
        const auto application =
            journey.applyTracking(attempt, map, candidate, source, time, resolvedGoal);
        if (application == GroundTrackingApplication::refused) {
            invalidated_ = true;
            pending_.reset();
            return {GroundTrackingAdvance::refused, false};
        }
        const bool arrived = application == GroundTrackingApplication::arrived;
        if (journey.executeTerminal)
            acknowledge(journey.world.state(), attempt.acknowledgedSource());
        return {arrived ? GroundTrackingAdvance::arrived : GroundTrackingAdvance::continued,
                candidate.movement.reachedPathEnd};
    }

    template <GroundContinuationJourney Journey>
    [[nodiscard]] auto prepareArrival(Journey& journey,
                                      const MovementController& cursor,
                                      physics_detail::PhysicsWorldAttempt& attempt,
                                      const physics_detail::VelocityControlMap& map,
                                      Vec3 goal,
                                      Vec3 acceleration,
                                      std::size_t resting) {
        using Candidate =
            decltype(journey.terminalCandidate(cursor, attempt, map, goal, acceleration, resting));
        using Preparation = std::variant<Candidate, physics_detail::PhysicsBranchFailure>;
        // Preserve the reason when no candidate exists. A stale source is not
        // a work shortage, and neither result grants a new execution attempt.
        if (!acceptsSource(attempt))
            return Preparation{physics_detail::PhysicsBranchFailure::staleSource};
        if (resting > std::numeric_limits<std::size_t>::max() - journey.terminalApproachSteps)
            throw std::overflow_error("arrival continuation step extent");
        const auto count = journey.terminalApproachSteps + resting;
        const auto hold = stoppingCredits(std::max(count, backup_ ? backup_->size() : 0U));
        if (hold > std::numeric_limits<std::size_t>::max() - 2)
            throw std::overflow_error("arrival continuation work extent");
        try {
            return Preparation{journey.work.withReserved(hold + 2, [&] {
                return journey.terminalCandidate(cursor, attempt, map, goal, acceleration, resting);
            })};
        } catch (const physics_detail::PhysicsRolloutError& error) {
            if (error.cause != physics_detail::PhysicsBranchFailure::workLimit)
                throw;
            std::cout << "ground_arrival_preparation_refused cause=" << int(error.cause) << '\n';
            return Preparation{error.cause};
        }
    }
    // N complete stop applications: sum_{i=1..N}(i+6) operations, plus N+1
    // for its independent initial certification. Six = three capture/setup,
    // one restart, one apply admission, one source validation. Current capture
    // may already be paid; reserving it again is conservative, never a refund.
    [[nodiscard]] static std::size_t stoppingCredits(std::size_t count) {
        const auto maximum = std::numeric_limits<std::size_t>::max();
        // Six per-frame API operations above plus one initial replay operation
        // per command. These count contracts, not behavioral settings.
        constexpr std::size_t overhead = 6 + 1;
        if (count == maximum || count > maximum / (count + 1))
            throw std::overflow_error("stopping continuation work extent");
        const auto replay = count * (count + 1) / 2;
        if (count > (maximum - replay - 1) / overhead)
            throw std::overflow_error("stopping continuation work extent");
        return replay + overhead * count + 1;
    }

    template <GroundContinuationJourney Journey>
    [[nodiscard]] GroundTrackingPreparation prepare(Journey& journey,
                                                    MovementController& cursor,
                                                    physics_detail::PhysicsWorldAttempt& attempt,
                                                    const physics_detail::VelocityControlMap& map,
                                                    const PhysicsState& source,
                                                    Vec3 goal,
                                                    std::size_t leg,
                                                    std::size_t tick,
                                                    std::size_t remaining) {
        if (!acceptsSource(attempt))
            return {GroundTrackingChoice::refused,
                    {},
                    physics_detail::PhysicsBranchFailure::staleSource,
                    std::nullopt};
        if (execution_)
            return {GroundTrackingChoice::stopping, {}, {}, std::nullopt};
        pending_.reset();
        motion_detail::ControllerStepTransaction checkpoint{cursor};
        if (journey.neutralPreviewSteps
            > std::numeric_limits<std::size_t>::max() - journey.terminalApproachSteps)
            throw std::overflow_error("tracking continuation step extent");
        const auto tailCount = journey.terminalApproachSteps + journey.neutralPreviewSteps;
        const auto hold = stoppingCredits(std::max(tailCount, backup_ ? backup_->size() : 0U));
        if (hold > std::numeric_limits<std::size_t>::max() - 2)
            throw std::overflow_error("tracking continuation work extent");
        GroundTrackingPreparation result;
        try {
            result = journey.work.withReserved(hold + 2, [&] {
                GroundTrackingPreparation selected;
                selected.step =
                    journey.prepareTracking(cursor, attempt, map, source, goal, leg, tick);
                if (selected.step.deferredIntent) {
                    selected.choice = GroundTrackingChoice::deferred;
                    return selected;
                }
                if (selected.step.movement.movement.valid
                    && remaining > journey.terminalApproachSteps + 1) {
                    const bool accepted = prepareTail(
                        journey, cursor, attempt, map, source, selected.step.movement, remaining);
                    selected.continuation = pending_->certificate;
                    if (accepted)
                        selected.choice = GroundTrackingChoice::tracking;
                }
                return selected;
            });
        } catch (const physics_detail::PhysicsRolloutError& error) {
            if (error.cause != physics_detail::PhysicsBranchFailure::workLimit)
                throw;
            result.refusal = error.cause;
        }
        if (result.choice == GroundTrackingChoice::tracking
            || result.choice == GroundTrackingChoice::deferred) {
            checkpoint.commit();
            return result;
        }
        if (backup_) {
            result.choice = GroundTrackingChoice::stopping;
            std::cout << "ground_tracking_stop_selected leg=" << leg << " tick=" << tick
                      << " steps=" << backup_->size() << " cause=" << int(result.refusal) << '\n';
        }
        return result;
    }

    void acknowledge(const PhysicsState& actual,
                     std::optional<physics_detail::PhysicsSourceStamp> source) {
        if (!pending_ || !pending_->certificate.first
            || !sameInputState(actual, pending_->certificate.first->observation) || !source)
            throw std::runtime_error("tracking continuation acknowledgement mismatch");
        backup_ = pending_->sequence.tail;
        acknowledgedSource_ = std::move(source);
        pending_.reset();
    }

    template <GroundContinuationJourney Journey>
    [[nodiscard]] bool advance(Journey& journey,
                               const MovementController& cursor,
                               physics_detail::PhysicsWorldAttempt& attempt,
                               const PhysicsState& source,
                               std::size_t remaining,
                               std::size_t leg,
                               std::size_t tick) {
        if (!acceptsSource(attempt))
            return false;
        const auto& plan = *cursor.motionPlan();
        const auto acceleration =
            (source.velocity - journey.previousVelocity) / journey.scenario.timeStep;
        GroundStoppingPolicy policy{
            {cursor.agent(), *plan.constraint(), plan.clearanceRadius(), journey.offset},
            GroundRestRule{}};
        if (!execution_) {
            if (!backup_ || backup_->size() > remaining)
                return false;
            const auto certificate = physics_detail::certifyPhysicsContinuation(
                attempt.preview(),
                source,
                acceleration,
                backup_->size(),
                backup_->interval(),
                [&](std::size_t i) { return backup_->at(i); },
                policy);
            if (!certificate.accepted())
                return false;
            execution_.emplace(GroundStoppingCandidate<Sequence>{*backup_, certificate, 0},
                               remaining);
        }
        const auto result =
            execution_->step(attempt,
                             journey.world,
                             policy,
                             acceleration,
                             physics_detail::PhysicsApplicationPermission::permitted,
                             journey.stepAdmission);
        const auto* actual = result.physics();
        if (actual && actual->completed()) {
            journey.previousVelocity = result.sourceVelocity;
            ++journey.elapsed;
            const auto p = actual->observation.position - journey.offset;
            const auto v = actual->observation.velocity;
            std::cout << "ground_tracking_stop_application leg=" << leg << " tick=" << tick
                      << " elapsed=" << journey.elapsed << " x=" << p.x << " y=" << p.y
                      << " z=" << p.z << " vx=" << v.x << " vy=" << v.y << " vz=" << v.z
                      << " work=" << journey.work.used() << '\n';
        }
        if (!result.succeeded()) {
            invalidated_ = true;
            return false;
        }
        acknowledgedSource_ = attempt.acknowledgedSource();
        if (execution_->phase() == GroundTerminalPhase::completed) {
            std::cout << "ground_tracking_rest_observed leg=" << leg << " tick=" << tick << '\n';
            journey.control = {};
            execution_.reset();
            backup_.reset();
        }
        return true;
    }

private:
    // O(1) comparison of already captured identity/version values. No live read,
    // replay, callback, allocation or new work grant. Identity pins no backend.
    // An unrelated World mutation terminates this owner, even at an identical
    // pose. A later fresh capture cannot silently renew its old Intent/source.
    [[nodiscard]] bool acceptsSource(const physics_detail::PhysicsWorldAttempt& attempt) {
        if (invalidated_)
            return false;
        if (acknowledgedSource_ && !attempt.continuesSource(*acknowledgedSource_)) {
            invalidated_ = true;
            return false;
        }
        return true;
    }
    template <GroundContinuationJourney Journey>
    [[nodiscard]] bool prepareTail(Journey& journey,
                                   const MovementController& cursor,
                                   physics_detail::PhysicsWorldAttempt& attempt,
                                   const physics_detail::VelocityControlMap& map,
                                   const PhysicsState& source,
                                   const NavigationDrivenMovement& tracking,
                                   std::size_t remaining) {
        const auto& plan = *cursor.motionPlan();
        const auto acceleration =
            (source.velocity - journey.previousVelocity) / journey.scenario.timeStep;
        const auto resting =
            std::min(journey.neutralPreviewSteps, remaining - 1 - journey.terminalApproachSteps);
        const auto tail = family_({map,
                                   backup_ ? backup_->control() : NavigationMotionControl{},
                                   {},
                                   journey.terminalApproachSteps,
                                   resting,
                                   journey.scenario.timeStep},
                                  tracking.next.motion.state.linearVelocity,
                                  tracking.next.observedAcceleration);
        const Prefix prototype{map.request(tracking.next.control), tail};
        GroundStoppingPolicy policy{
            {cursor.agent(), *plan.constraint(), plan.clearanceRadius(), journey.offset},
            GroundRestRule{}};
        const auto warm = physics_detail::certifyPhysicsContinuation(
            attempt.preview(),
            source,
            acceleration,
            prototype.size(),
            prototype.interval(),
            [&](std::size_t i) { return prototype.at(i); },
            policy);
        if (!warm.replay.succeeded)
            throw physics_detail::PhysicsRolloutError{warm.replay.failure, warm.last};
        if (warm.accepted())
            pending_.emplace(GroundStoppingCandidate<Prefix>{prototype, warm, 1});
        else
            pending_.emplace(prepareGroundStopping(attempt.preview(),
                                                   {cursor.agent(),
                                                    *plan.constraint(),
                                                    plan.clearanceRadius(),
                                                    journey.offset,
                                                    acceleration,
                                                    journey.dynamics().driver.sweeps},
                                                   prototype));
        return pending_->certificate.accepted();
    }
    std::optional<GroundStoppingCandidate<Prefix>> pending_;
    [[no_unique_address]] const Family family_;
    std::optional<Sequence> backup_;
    std::optional<GroundTerminalExecution<Sequence, GroundRestRule>> execution_;
    std::optional<physics_detail::PhysicsSourceStamp> acknowledgedSource_;
    bool invalidated_{};
};
} // namespace rgn::test_lab::test::ground
