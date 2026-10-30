#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/avoidance/local_avoidance.h>
#include <rgn/motion/constraints/movement_state_identity.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/control/reservation/continuation/entry.h>
#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <span>
#include <utility>
#include <vector>

#include <rgn_editor/actors/behavior/behavior.h>
#include <rgn_editor/actors/definition.h>
#include <rgn_editor/actors/runtime/actor_state.h>
#include <rgn_editor/actors/runtime/motion_publication.h>
#include <rgn_editor/coordination/reservations/actor_continuation.h>

#include "assertions.h"
namespace {
using namespace rgn;
using namespace rgn_editor;
using editor_tests::require;
using Status = MovementContinuationStatus;
constexpr float dt = .03125F;
class Support final : public TrajectoryConstraint {
public:
    std::uint64_t revision{1};
    mutable std::function<void()> onStamp;
    TrajectoryConstraintStamp stamp() const override {
        if (onStamp) {
            auto callback = std::move(onStamp);
            onStamp = {};
            callback();
        }
        return {navigation_domains::volume, 1, revision};
    }
    bool contains(Vec3 p) const override {
        return p.finite();
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        return a.finite() && b.finite() && radius >= 0;
    }
};
struct Fixture {
    std::vector<ActorState> actors{4};
    std::vector<ActorDefinition> definitions{4};
    std::shared_ptr<Support> support{std::make_shared<Support>()};
    std::shared_ptr<NavigationReservations> table{std::make_shared<NavigationReservations>()};
    LocalAvoidanceSystem solver;
    std::array<ActorMotionPublication, 4> staging;
    std::array<NavigationMotionSchedule, 2> forecasts;
    std::size_t frames{};
    explicit Fixture(float scale = 1,
                     bool reverse = false,
                     SmoothingMode mode = SmoothingMode::linear) {
        require(table->advance(1, 0) == ReservationStatus::success, "fixture clock");
        const Vec3 direction{reverse ? -1.F : 1.F, 0, 0};
        for (std::size_t i = 0; i < 3; ++i) {
            auto& actor = actors[i];
            actor.position = Vec3{0, static_cast<float>(i) * 3, 0} * scale;
            actor.dynamics.motion.state.transform.forward = direction;
            actor.routeRevision = 7;
            actor.reservation = NavigationReservationExecution{}
                                    .source(table)
                                    .owner(1, 101 + 17 * i)
                                    .body(.1F * scale);
            actor.avoidanceId = *solver.addAgent(actor.position);
            actor.trail = {actor.position};
            actor.runnable = true;
            actor.arrived = actor.parked = i == 2;
            if (i == 2) {
                definitions[i].behavior.kind = BehaviorKind::idle;
                actor.velocity.x = -0.F;
                actor.acceleration.y = -0.F;
                continue;
            }
            auto profile = definitions[i].profile;
            profile.domains = {navigation_domains::volume};
            profile.radius = .1F * scale;
            profile.maximumSpeed = 2 * scale;
            profile.maximumAcceleration = profile.maximumDeceleration = 4 * scale;
            profile.maximumJerk = 8 * scale;
            MovementControllerSettings tracking;
            tracking.waypointTolerance = tracking.arrivalTolerance = .05F * scale;
            tracking.lookAheadDistance = tracking.slowdownDistance = 2 * scale;
            actor.controller = MovementController(profile, tracking);
            actor.targets = {actor.position + direction * (2 * scale)};
            Path path;
            path.points = {{actor.position}, {actor.targets.front()}};
            MotionPlanSettings fitting;
            fitting.smoothing.mode = mode;
            fitting.fitting.agentRadius = profile.radius;
            require(actor.controller.setMotionPlan(
                        MotionPlan::buildConstrained(path, support, 0, fitting)),
                    "fixture plan");
            forecasts[i] = buildMotionSchedule(
                actor.controller,
                actor.observedMovement(),
                NavigationMotionScheduleSettings{}.step(dt).steps(2048).hold(0));
            require(forecasts[i].status == PathStatus::success, "fixture forecast");
            auto& points = actor.reservedPoints;
            points.push_back({actor.position, 0});
            const auto start = static_cast<double>(frames) * dt;
            if (frames)
                points.push_back({actor.position, start});
            for (std::size_t p = 1; p < forecasts[i].points.size(); ++p)
                points.push_back(
                    {forecasts[i].points[p].position, start + forecasts[i].points[p].seconds});
            frames += forecasts[i].steps;
        }
        const double end = static_cast<double>(frames + 2) * dt;
        std::array<NavigationReservationRequest, 3> requests;
        for (std::size_t i = 0; i < 3; ++i) {
            auto& actor = actors[i];
            if (i == 2)
                actor.reservedPoints = {{actor.position, 0}};
            actor.reservedPoints.push_back(
                {i < 2 ? forecasts[i].terminal.position : actor.position, end});
            requests[i] = {
                actor.reservation->identity, actor.reservation->radius, actor.reservedPoints};
        }
        require(table->reserveAll(1, requests).status == ReservationStatus::success,
                "fixture group publication");
        definitions[3].enabled = false;
    }
    ActorContinuationCapture capture(const QueryControl& control = {}) {
        return captureReservedActorContinuation(actors, definitions, table, dt, 8, 0, control);
    }
    ActorContinuationCapture capturePrepared(const QueryControl& control = {}) {
        auto first = snapshotMotionController(actors[0].controller);
        auto second = snapshotMotionController(actors[1].controller);
        require(first && second, "independent staged controller snapshots");
        std::array<MovementController, 2> staged{std::move(*first), std::move(*second)};
        auto sources = members();
        std::array<PreparedActorContinuationMember, 3> prepared;
        for (std::size_t i = 0; i < prepared.size(); ++i) {
            sources[i].controller = i < staged.size() ? &staged[i] : nullptr;
            prepared[i] = {i, sources[i]};
            actors[i].reservation.reset();
        }
        // The live group has NOT received its future bindings when native
        // source callbacks execute. Mutating borrowed staging then must not
        // alter a later member's captured binding or intended revision.
        support->onStamp = [&] {
            for (std::size_t i = 0; i < prepared.size(); ++i)
                require(!actors[i].reservation, "capture precedes live binding publication");
            prepared[1].movement.revision = 0;
            prepared[1].movement.controller = nullptr;
            prepared[1].movement.execution = {};
            prepared[1].actorIndex = actors.size();
        };
        auto result = capturePreparedReservedActorContinuation(
            prepared, actors.size(), table, dt, 8, 0, control);
        for (std::size_t i = 0; i < sources.size(); ++i)
            actors[i].reservation = sources[i].execution;
        // staged controllers and input records die on return. Neither is the
        // live controller nor the retained native execution owner.
        return result;
    }
    std::array<ReservedMovementMember, 3> members() const {
        std::array<ReservedMovementMember, 3> result;
        for (std::size_t i = 0; i < 3; ++i)
            result[i] = {i < 2 ? &actors[i].controller : nullptr,
                         *actors[i].reservation,
                         actors[i].observedMovement(),
                         actors[i].routeRevision + 1};
        return result;
    }
    std::array<ReservedMovementObservation, 3> observations() const {
        std::array<ReservedMovementObservation, 3> result;
        for (std::size_t i = 0; i < 3; ++i)
            result[i] = {actors[i].reservation->identity,
                         actors[i].routeRevision + 1,
                         actors[i].observedMovement()};
        return result;
    }
};
void playback(bool prepared = false) {
    for (const float scale : {.5F, 1.F, 4.F})
        for (const bool reverse : {false, true})
            for (const auto mode : {SmoothingMode::linear, SmoothingMode::cubicHermite}) {
                Fixture f(scale, reverse, mode);
                auto budget = std::make_shared<RetainedMemoryBudget>(1U << 20);
                QueryControl control;
                control.memoryBudget = budget;
                auto captured = prepared ? f.capturePrepared(control) : f.capture(control);
                require(captured.status == Status::ready && captured.value,
                        "owned host capture admitted");
                auto reference = ReservedMovementContinuation::capture(f.members(), dt);
                require(reference.info().active, "independent native reference ready");
                const auto retained = budget->used();
                std::array<ReservedMovementStep, 3> expected;
                for (std::size_t frame = 0; frame <= f.frames; ++frame) {
                    const auto observations = f.observations();
                    const auto result = captured.value->advance(
                        f.actors, static_cast<double>(frame) * static_cast<double>(dt));
                    require(result.status == Status::success, "whole native frame authorized");
                    require(reference.step(observations, expected).status == Status::success,
                            "independent native frame authorized");
                    const auto actual = captured.value->frames();
                    for (std::size_t i = 0; i < expected.size(); ++i)
                        require(
                            motion_detail::identicalMovementState(actual[i].next, expected[i].next),
                            "host adapter preserves exact native states, including waits");
                    require(captured.value->audit().execution.steps == frame + 1
                                && captured.value->audit().appliedFrames == frame,
                            "authorization cannot acknowledge a physical frame");
                    require(
                        publishActorMotionFrame(f.actors, f.staging, f.solver, f.solver, dt, 4096)
                                .status
                            == ActorPublicationStatus::success,
                        "whole native physical state published");
                    captured.value->applied(f.actors);
                    for (std::size_t i = 0; i < expected.size(); ++i) {
                        require(motion_detail::identicalMovementState(
                                    f.actors[i].observedMovement(), expected[i].next),
                                "published observations are native next, not Euler reconstruction");
                        const auto progress =
                            motion_detail::MovementContinuationAccess::progress(reference, i);
                        require(f.actors[i].executionProgress.has_value() == progress.has_value(),
                                "fixed members have no fictitious progress owner");
                        if (progress)
                            require(f.actors[i].movementProgress().pathPointIndex
                                            == progress->pathPointIndex
                                        && f.actors[i].movementProgress().secondsWithoutProgress
                                               == progress->secondsWithoutProgress,
                                    "progress comes from the executed controller");
                        if (expected[i].controlled && expected[i].movement.reachedPathEnd)
                            f.actors[i].arrived = f.actors[i].parked = true;
                    }
                    require(budget->used() == retained,
                            "retained workspace never resets per frame");
                }
                require(f.actors[0].arrived && f.actors[1].arrived,
                        "both independent routes terminate at native rest");
                captured.value.reset();
                require(budget->used() == 0, "last owner returns every admitted byte");
            }
}
void preparedRefusals() {
    for (unsigned kind = 0; kind < 14; ++kind) {
        Fixture f;
        const auto source = f.members();
        std::array<PreparedActorContinuationMember, 3> prepared;
        for (std::size_t i = 0; i < prepared.size(); ++i)
            prepared[i] = {i, source[i]};
        auto budget = std::make_shared<RetainedMemoryBudget>(kind == 9 ? 1 : 1U << 20);
        QueryControl control;
        control.memoryBudget = budget;
        float step = dt;
        double hold = 8;
        if (kind == 2)
            prepared.back().actorIndex = f.actors.size();
        if (kind == 3)
            prepared[1].actorIndex = prepared[0].actorIndex;
        if (kind == 4)
            std::swap(prepared[0], prepared[1]);
        if (kind == 5)
            prepared[1].movement.execution.table = std::make_shared<NavigationReservations>();
        if (kind == 6)
            step = 0;
        if (kind == 7)
            hold = 0;
        if (kind == 8)
            control.cancellationFlag = std::make_shared<std::atomic_bool>(true);
        if (kind == 10) {
            PreparedActorContinuationMember unbound;
            prepared[1] = unbound;
        }
        if (kind == 11)
            prepared[0].fixedHoldMargin = 0;
        if (kind == 12)
            prepared[2].fixedHoldMargin = -1;
        if (kind == 13)
            prepared[2].fixedHoldMargin = std::numeric_limits<float>::infinity();
        const auto before = f.actors[0].observedMovement();
        const auto count = f.table->info().points;
        const auto result = capturePreparedReservedActorContinuation(
            kind == 0 ? std::span<const PreparedActorContinuationMember>{} : prepared,
            kind == 1 ? 2 : f.actors.size(),
            f.table,
            step,
            hold,
            0,
            control);
        require(
            !result.value && result.status != Status::ready && budget->used() == 0
                && f.table->info().points == count && f.actors[0].reservation->table == f.table
                && motion_detail::identicalMovementState(before, f.actors[0].observedMovement()),
            "invalid staging, interruption and admission publish nothing and release credit");
    }
}
void fixedPadding() {
    for (const bool exact : {false, true}) {
        Fixture f;
        auto native = f.members();
        std::array<PreparedActorContinuationMember, 3> input;
        for (std::size_t i = 0; i < input.size(); ++i)
            input[i] = {i, native[i]};
        if (exact)
            input[2].fixedHoldMargin = 0;
        auto result =
            exact
                ? capturePreparedReservedActorContinuation(
                      input, f.actors.size(), f.table, dt, 8, .025F)
                : captureReservedActorContinuation(f.actors, f.definitions, f.table, dt, 8, .025F);
        require(result.value && result.value->advance(f.actors, 0).status == Status::success,
                "both inherited and explicit fixed padding admit execution");
        const auto sample = f.table->sample(1, native[2].execution.identity, dt);
        require(sample.status == ReservationStatus::success
                    && sample.radius == native[2].execution.radius + (exact ? 0.F : .025F),
                "renewed fixed holds preserve the explicitly selected padding contract");
    }
}
void refusals() {
    for (unsigned kind = 0; kind < 5; ++kind) {
        Fixture f;
        QueryControl control;
        auto cancel = std::make_shared<std::atomic_bool>(false);
        control.cancellationFlag = cancel;
        auto captured = f.capture(control);
        require(captured.value != nullptr, "refusal fixture ready");
        const auto before = f.actors.front().observedMovement();
        if (kind == 0)
            cancel->store(true);
        if (kind == 1)
            ++f.actors.front().routeRevision;
        if (kind == 2)
            ++f.support->revision;
        if (kind == 3)
            captured.value->revoke();
        const auto result = captured.value->advance(f.actors, kind == 4 ? dt : 0);
        require(result.status != Status::success && !result.active
                    && captured.value->frames().empty()
                    && captured.value->audit().appliedFrames == 0
                    && motion_detail::identicalMovementState(before,
                                                             f.actors.front().observedMovement()),
                "refusal/revocation publishes no physical observation");
    }
    Fixture f;
    QueryControl small;
    small.memoryBudget = std::make_shared<RetainedMemoryBudget>(1);
    require(f.capture(small).status == Status::budgetExceeded && small.memoryBudget->used() == 0,
            "capture admission refuses without retained credit");
    f.definitions[0].behavior.kind = BehaviorKind::loop;
    require(f.capture().status == Status::unsupportedCapability,
            "repeating programs cannot silently become once routes");
    f.definitions[0].behavior.kind = BehaviorKind::once;
    auto owner = f.capture().value;
    require(owner && owner->advance(f.actors, 0).status == Status::success,
            "host publication refusal fixture authorized");
    const auto before = f.actors[0].observedMovement();
    require(f.solver.removeAgent(f.actors[1].avoidanceId), "remove second solver identity");
    require(publishActorMotionFrame(f.actors, f.staging, f.solver, f.solver, dt, 4096).status
                == ActorPublicationStatus::synchronizationFailed,
            "physical host publication may refuse after native authorization");
    require(motion_detail::identicalMovementState(before, f.actors[0].observedMovement())
                && owner->audit().execution.steps == 1 && owner->audit().appliedFrames == 0,
            "native authorization does not publish a host prefix or an acknowledgement");
    owner->revoke();
    require(!owner->audit().execution.active, "host failure revokes further execution");
    Fixture nested;
    auto live = nested.capture().value;
    nested.support->onStamp = [&] {
        require(live->advance(nested.actors, dt).status == Status::invalidRequest
                    && nested.table->info().seconds == 0,
                "reentrant advance cannot renew holds or invalidate its outer frame");
    };
    require(live->advance(nested.actors, 0).status == Status::success,
            "outer authorization survives a refused reentrant call");
    live->revoke();
    Fixture throwing;
    auto exceptional = throwing.capture().value;
    throwing.support->onStamp = [] { throw 7; };
    bool propagated{};
    try {
        static_cast<void>(exceptional->advance(throwing.actors, 0));
    } catch (int) {
        propagated = true;
    }
    require(propagated && !exceptional->audit().execution.active && exceptional->frames().empty(),
            "foreign exceptions revoke the adapter and propagate without a physical frame");
}
} // namespace
int main() {
    try {
        playback();
        playback(true);
        preparedRefusals();
        fixedPadding();
        refusals();
        std::cout << "actor_continuation_playbacks=24 prepared_refusal_axes=14 "
                     "refusal_axes=5 host_publication_refusal=1\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
