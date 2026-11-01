#pragma once

#include <rgn/engine/session/execution/service_update.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cstddef>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>

#include "../../src/physics/context.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_continuation.h"
#include "ground_terminal_execution.h"
#include "ground_terminal_service.h"
#include "ground_world_fixture.h"
#include "physical_preparation_contract.h"
#include "service_capture_contract.h"
#include "service_terminal_contract.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::service_owned_terminal {
using namespace physics_detail;
using ground::require;
using service_terminal::Context;
using service_terminal::Execution;
using service_terminal::Outcome;
using service_terminal::Prepared;
using service_terminal::Publication;
using Producer =
    ground::GroundTerminalServicePreparation<service_terminal::Sequence, PhysicsWorldAttempt>;
using Slot = Producer::Slot;
static_assert(!std::is_copy_constructible_v<Slot> && !std::is_move_constructible_v<Slot>);
static_assert(!std::is_constructible_v<Prepared,
                                       Execution&,
                                       PhysicsWorldAttempt&,
                                       ground::GroundContinuationPolicy&,
                                       Vec3>);

inline Publication publish(Context& f,
                           Execution& execution,
                           PhysicsWorldAttempt& attempt,
                           Slot& slot,
                           NavigationDrivenState observed,
                           Vec3 acceleration,
                           Outcome outcome,
                           bool wrongInterval) {
    auto map = f.map;
    if (outcome == Outcome::unrepresentable)
        map.coefficients = {};
    Producer captured{
        execution,
        attempt,
        slot,
        map,
        f.journey.offset,
        acceleration,
        ground::GroundArrivalRule{f.endpoint, f.journey.settings.tracking.arrivalTolerance}};
    physical_preparation::CountedPreparation producer{captured};
    const auto settings = f.journey.dynamics();
    require(!settings.parkingEnabled && !slot,
            "native preparation begins in an empty caller-owned frame slot");
    auto interval = f.journey.scenario.timeStep;
    if (outcome == Outcome::sourceMismatch) {
        if (wrongInterval)
            interval *= 2;
        else
            observed.observedAcceleration += Vec3{f.scale, 0, 0};
    }
    const engine_detail::ServiceDrivenPreparation input{&producer, settings, observed};
    Publication result{
        std::nullopt,
        NavigationDrivenStepReceipt{NavigationDrivenStepOrigin::hostParking, std::nullopt},
        false};
    const auto work = f.journey.work.used();
    try {
        result.output = engine_detail::ServiceUpdate::update(f.session.service,
                                                             f.session.agent,
                                                             observed.movementState(),
                                                             interval,
                                                             &input,
                                                             nullptr,
                                                             &result.receipt);
    } catch (const std::invalid_argument&) {
        result.mismatch = true;
    }
    require(slot && slot->prepared() && slot->command()->sourceAcceleration == acceleration,
            "actual Service callback materializes its complete lease without a World application");
    // One replay restart API operation, then one operation per actual replayed
    // command. Frame capture/application have their separately charged owners.
    constexpr std::size_t restartOperations = 1;
    require(producer.calls == 1
                && f.journey.work.used() - work
                       == slot->result().certificate.replay.written + restartOperations,
            "Service pays the same complete replay exactly once on the parent ledger");
    require(result.mismatch == (outcome == Outcome::sourceMismatch) && !captured.valid(),
            "one claimed producer retains original exception and never renews its frame slot");
    return result;
}
inline bool
frame(Context& f, Execution& execution, Outcome outcome, bool wrongInterval, std::size_t index) {
    const auto source = f.journey.world.state();
    const auto interval = f.journey.scenario.timeStep;
    const float time = float(f.setup + index) * interval;
    PhysicsWorldAttempt attempt{
        f.journey.world, f.workers, f.memory, f.journey.work, 16384, 0, time};
    Slot slot;
    const auto capture = attempt.preview().linearSource();
    require(bool(capture), "same closed linear source, without replay or a lease before Service");
    NavigationDrivenState observed;
    observed.motion.state = linearMotionState(*capture, f.journey.offset);
    observed.observedAcceleration = (source.velocity - f.previous) / interval;
    observed.control = f.control;
    require(f.reservation->advance(1, double(time)) == ReservationStatus::success,
            "fixed reference clock follows actual frames");
    if (f.late && outcome == Outcome::reservationRefusal)
        require(f.reservation->advance(2, double(time)) == ReservationStatus::success,
                "explicit host invalidation without replacement grant");
    const auto publication = publish(f,
                                     execution,
                                     attempt,
                                     slot,
                                     observed,
                                     observed.observedAcceleration,
                                     outcome,
                                     wrongInterval);
    require(!attempt.applicationConsumed() && sameInputState(source, f.journey.world.state()),
            "Service returns before host physics advances");
    if (publication.mismatch) {
        require(!publication.receipt, "mismatch publishes no receipt");
        return false;
    }
    if (outcome == Outcome::reservationRefusal || outcome == Outcome::unrepresentable) {
        service_terminal::rejected(f, *slot, attempt, publication, outcome);
        return false;
    }
    service_terminal::admitted(f, *slot, publication);
    if (outcome == Outcome::staleApplication) {
        service_terminal::stale(f, *slot, attempt, source);
        return false;
    }
    service_terminal::acknowledged(
        f, execution, *slot, attempt, *publication.output, source, index);
    return true;
}
inline std::size_t execute(Context& f, Outcome outcome, bool wrongInterval) {
    return service_terminal::executeWith(f, outcome, wrongInterval, service_owned_terminal::frame);
}

struct OracleFailure {};
class ThrowingConstraint final : public TrajectoryConstraint {
public:
    explicit ThrowingConstraint(const TrajectoryConstraint& source) : source_(source) {}
    TrajectoryConstraintStamp stamp() const override {
        return source_.stamp();
    }
    bool contains(Vec3 point) const override {
        return source_.contains(point);
    }
    bool permitsSegment(Vec3, Vec3, float) const override {
        ++calls;
        throw OracleFailure{};
    }
    mutable std::size_t calls{};

private:
    const TrajectoryConstraint& source_;
};
inline void occupied(Context& f, PhysicsWorldAttempt& attempt, bool foreign) {
    Execution first{f.candidate, f.candidate.sequence.size()},
        second{f.candidate, f.candidate.sequence.size()};
    Slot slot;
    first.prepareInto(slot, attempt, f.policy(), {});
    require(slot && slot->prepared(), "owner constructs its lease directly in bounded storage");
    const auto* address = std::addressof(*slot);
    const auto work = f.journey.work.used();
    bool refused{};
    auto& requested = foreign ? second : first;
    try {
        requested.prepareInto(slot, attempt, f.policy(), {});
    } catch (const std::logic_error&) {
        refused = true;
    }
    require(refused && std::addressof(*slot) == address && f.journey.work.used() == work
                && requested.phase() == ground::GroundTerminalPhase::refused,
            "occupied destination is neither erased nor replayed");
    require(slot->prepared() == foreign
                && first.phase()
                       == (foreign ? ground::GroundTerminalPhase::prepared
                                   : ground::GroundTerminalPhase::refused),
            "foreign active lease remains intact; same-owner second preparation is terminal");
    slot.reset();
    require(first.phase() == ground::GroundTerminalPhase::refused && f.journey.work.used() == work,
            "explicit abandonment releases storage but refunds no work");
}
inline void quota(Context& f, PhysicsWorldAttempt& attempt) {
    Execution execution{f.candidate, f.candidate.sequence.size()};
    Slot slot;
    Producer captured{
        execution,
        attempt,
        slot,
        f.map,
        f.journey.offset,
        {},
        ground::GroundArrivalRule{f.endpoint, f.journey.settings.tracking.arrivalTolerance}};
    physical_preparation::CountedPreparation producer{captured};
    const auto source = attempt.preview().linearSource();
    require(bool(source), "quota witness retains its closed physical source");
    NavigationDrivenState observed;
    observed.motion.state = linearMotionState(*source, f.journey.offset);
    const auto settings = f.journey.dynamics();
    const engine_detail::ServiceDrivenPreparation input{&producer, settings, observed};
    const auto radius = f.journey.scenario.agent.radius + f.journey.scenario.agent.halfHeight;
    require(f.session.service.setReservationExecution(f.session.agent,
                                                      NavigationReservationExecution{}
                                                          .source(f.reservation)
                                                          .owner(1, 1)
                                                          .body(radius, f.journey.offset)),
            "quota failure uses the same reserved Service admission");
    std::optional<NavigationDrivenStepReceipt> receipt{
        NavigationDrivenStepReceipt{NavigationDrivenStepOrigin::hostParking, std::nullopt}};
    const auto used = f.journey.work.used();
    const auto result = f.journey.work.withReserved(f.journey.work.remaining(), [&] {
        return engine_detail::ServiceUpdate::update(f.session.service,
                                                    f.session.agent,
                                                    observed.movementState(),
                                                    f.journey.scenario.timeStep,
                                                    &input,
                                                    nullptr,
                                                    &receipt);
    });
    require(slot && !slot->prepared()
                && slot->result().certificate.replay.failure == PhysicsBranchFailure::workLimit,
            "raw replay work refusal survives materialization in the owned slot");
    require(producer.calls == 1 && !result.movement.valid && !receipt && result.driven
                && result.driven->status == NavigationDrivenStatus::commandRejected
                && result.driven->modelSteps == 0,
            "refused complete preparation publishes no candidate or logical origin");
    require(execution.phase() == ground::GroundTerminalPhase::refused
                && f.journey.work.used() == used && !attempt.applicationConsumed(),
            "denied allowance neither retries nor refunds earlier paid work");
}
inline void exceptional(Context& f, PhysicsWorldAttempt& attempt) {
    Execution execution{f.candidate, f.candidate.sequence.size()};
    Slot slot;
    const auto& plan = *f.reference.motionPlan();
    ThrowingConstraint oracle{*plan.constraint()};
    ground::GroundContinuationPolicy policy{f.reference.agent(),
                                            oracle,
                                            plan.clearanceRadius(),
                                            f.journey.offset,
                                            f.endpoint,
                                            f.journey.settings.tracking.arrivalTolerance};
    const auto work = f.journey.work.used();
    bool caught{};
    try {
        execution.prepareInto(slot, attempt, policy, {});
    } catch (const OracleFailure&) {
        caught = true;
    }
    require(caught && !slot && oracle.calls == 1
                && execution.phase() == ground::GroundTerminalPhase::refused
                && f.journey.work.used() > work,
            "constructor exception leaves empty storage, terminal owner and spent work");
    const auto spent = f.journey.work.used();
    execution.prepareInto(slot, attempt, policy, {});
    require(slot && !slot->prepared() && oracle.calls == 1 && f.journey.work.used() == spent,
            "empty storage cannot silently restart a failed execution");
}
inline std::size_t slotChecks(Context& f, Outcome, bool) {
    const auto source = f.journey.world.state();
    const float time = float(f.setup) * f.journey.scenario.timeStep;
    PhysicsWorldAttempt attempt{
        f.journey.world, f.workers, f.memory, f.journey.work, 16384, 0, time};
    for (bool foreign : {false, true})
        occupied(f, attempt, foreign);
    quota(f, attempt);
    exceptional(f, attempt);
    require(!attempt.applicationConsumed() && sameInputState(source, f.journey.world.state()),
            "slot ownership/failure never applies World");
    return 0;
}
inline void run() {
    std::cout << "service_owned_terminal_contract_begin\n";
    std::size_t frames{};
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true}) {
            frames += service_terminal::withContext(scale,
                                                    turn,
                                                    Outcome::complete,
                                                    false,
                                                    false,
                                                    "service_owned_terminal_case",
                                                    execute);
            for (bool late : {false, true}) {
                for (auto outcome : {Outcome::reservationRefusal,
                                     Outcome::staleApplication,
                                     Outcome::unrepresentable})
                    frames += service_terminal::withContext(
                        scale, turn, outcome, false, late, "service_owned_terminal_case", execute);
                for (bool wrong : {false, true})
                    frames += service_terminal::withContext(scale,
                                                            turn,
                                                            Outcome::sourceMismatch,
                                                            wrong,
                                                            late,
                                                            "service_owned_terminal_case",
                                                            execute);
            }
            service_terminal::withContext(scale,
                                          turn,
                                          Outcome::complete,
                                          false,
                                          false,
                                          "service_owned_slot_case",
                                          slotChecks);
        }
    require(
        frames == 462,
        "same six complete sequences and thirty moving prefixes as independently prepared leases");
    std::cout << "service_owned_terminal_contract cases=66 categories=5 sequences=6 frames="
              << frames << " slot_checks=24\n";
}
} // namespace rgn::test_lab::test::service_owned_terminal
