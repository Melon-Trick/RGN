#pragma once

#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/preparation/driven_step.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <variant>

#include "../../src/physics/context.h"
#include "../../src/physics/continuation.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_continuation.h"
#include "ground_terminal_candidate.h"
#include "ground_terminal_execution.h"
#include "ground_terminal_sequence.h"
#include "ground_tracking_contract.h"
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
    using StoppingExecution = GroundTerminalExecution<Sequence, GroundRestRule>;
    using PreparedStop =
        typename StoppingExecution::template PreparedStep<physics_detail::PhysicsWorldAttempt>;
    using StopSlot = std::optional<PreparedStop>;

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

    template <GroundArrivalPreparationSource Journey>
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

    template <GroundTrackingPreparationSource Journey>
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

    // Split the existing stop protocol at its external effect boundary. Source,
    // actual derivative, anchor frame and deadline are explicit; no live World
    // or host application port is available during this preparation. All policy
    // borrows end inside prepareInto. Initial check AND suffix replay stay intact.
    // Occupied storage is a programming refusal before any replay; it is not
    // silently erased. Caller keeps this owner/attempt alive through disposal.
    // O(1) own facts/storage plus existing O(H) replay(s) for H remaining steps;
    // sequence/policy/backend/callback/allocation/reclamation costs stay separate.
    [[nodiscard]] GroundTrackingStopPreparation
    prepareAdvance(const MovementController& cursor,
                   physics_detail::PhysicsWorldAttempt& attempt,
                   const PhysicsState& source,
                   Vec3 acceleration,
                   Vec3 offset,
                   std::size_t remaining,
                   StopSlot& destination) {
        if (destination)
            throw std::logic_error("stopping preparation requires an empty owned slot");
        GroundTrackingStopPreparation prepared;
        prepared.step.sourceVelocity = source.velocity;
        if (invalidated_)
            return prepared;
        if (!acceptsSource(attempt)) {
            prepared.step.status = GroundTerminalStepStatus::certificateRejected;
            prepared.step.certificate.failure = physics_detail::PhysicsContinuationFailure::replay;
            prepared.step.certificate.replay.failure =
                physics_detail::PhysicsBranchFailure::staleSource;
            return prepared;
        }
        const auto& plan = *cursor.motionPlan();
        GroundStoppingPolicy policy{
            {cursor.agent(), *plan.constraint(), plan.clearanceRadius(), offset}, GroundRestRule{}};
        if (!execution_) {
            if (!backup_)
                return prepared;
            if (backup_->size() > remaining) {
                prepared.step.status = GroundTerminalStepStatus::horizonRejected;
                return prepared;
            }
            const auto certificate = physics_detail::certifyPhysicsContinuation(
                attempt.preview(),
                source,
                acceleration,
                backup_->size(),
                backup_->interval(),
                [&](std::size_t i) { return backup_->at(i); },
                policy);
            prepared.replayedSteps = certificate.replay.written;
            if (!certificate.accepted()) {
                prepared.step.status = GroundTerminalStepStatus::certificateRejected;
                prepared.step.certificate = certificate;
                return prepared;
            }
            execution_.emplace(GroundStoppingCandidate<Sequence>{*backup_, certificate, 0},
                               remaining);
        }
        execution_->prepareInto(destination, attempt, policy, acceleration);
        prepared.step = destination->result();
        if (prepared.step.certificate.replay.written
            > std::numeric_limits<std::size_t>::max() - prepared.replayedSteps)
            throw std::overflow_error("stopping replay receipt count extent");
        prepared.replayedSteps += prepared.step.certificate.replay.written;
        return prepared;
    }

    // Only the matching owner/attempt may apply or abandon a slot. Identity
    // checks are O(1) facts, not a new freshness/permission certificate. Reject
    // mismatches before callbacks/effects and never destroy a foreign lease.
    // Discard copies any refusal facts first in the caller, then terminates this
    // continuation without retry/refund or forcing the physical body to rest.
    void rejectAdvance(StopSlot& destination, const physics_detail::PhysicsWorldAttempt& attempt) {
        if (destination && (!execution_ || !execution_->owns(*destination, attempt)))
            throw std::logic_error("stopping slot belongs to another execution or attempt");
        invalidated_ = true;
        destination.reset();
    }

    template <GroundContinuationApplication Journey>
    [[nodiscard]] GroundTerminalStepResult
    applyAdvance(Journey& journey,
                 physics_detail::PhysicsWorldAttempt& attempt,
                 StopSlot& destination,
                 std::size_t leg,
                 std::size_t tick) {
        if (!destination || !execution_ || !execution_->owns(*destination, attempt))
            throw std::logic_error("stopping slot belongs to another execution or attempt");
        const auto result =
            destination->apply(journey.world,
                               physics_detail::PhysicsApplicationPermission::permitted,
                               journey.stepAdmission);
        // Destroy the consumed borrow BEFORE a completed execution owner can be
        // reset below. Values in result survive; no callback/controller view does.
        destination.reset();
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
            return result;
        }
        acknowledgedSource_ = attempt.acknowledgedSource();
        if (execution_->phase() == GroundTerminalPhase::completed) {
            std::cout << "ground_tracking_rest_observed leg=" << leg << " tick=" << tick << '\n';
            journey.control = {};
            execution_.reset();
            backup_.reset();
        }
        return result;
    }

    // Historical synchronous composition, with the same checks, two initial
    // replays, actual application, accounting and acknowledgement order.
    template <GroundContinuationJourney Journey>
    [[nodiscard]] bool advance(Journey& journey,
                               const MovementController& cursor,
                               physics_detail::PhysicsWorldAttempt& attempt,
                               const PhysicsState& source,
                               std::size_t remaining,
                               std::size_t leg,
                               std::size_t tick) {
        StopSlot destination;
        static_cast<void>(
            prepareAdvance(cursor,
                           attempt,
                           source,
                           (source.velocity - journey.previousVelocity) / journey.scenario.timeStep,
                           journey.offset,
                           remaining,
                           destination));
        if (!destination)
            return false;
        return applyAdvance(journey, attempt, destination, leg, tick).succeeded();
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
    template <GroundTrackingPreparationSource Journey>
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
    std::optional<StoppingExecution> execution_;
    std::optional<physics_detail::PhysicsSourceStamp> acknowledgedSource_;
    bool invalidated_{};
};
} // namespace rgn::test_lab::test::ground
