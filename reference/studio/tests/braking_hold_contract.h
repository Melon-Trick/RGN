#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/avoidance/local_avoidance.h>
#include <rgn/motion/control/navigation_motion_schedule.h>

#include <array>
#include <cmath>
#include <iostream>
#include <memory>

#include <rgn_editor/actors/runtime/motion_publication.h>
#include <rgn_editor/coordination/reservations/actor_continuation.h>

#include "stationary_guidance_fixture.h"

namespace braking_hold_test {
/// Existing public adapter only: this regression also links against the complete
/// parent SDK/editor archives. Braking at rest must hold; ordinary tracking at
/// rest must keep its future trajectory and reach its destination.
inline void capturedHold() {
    using namespace rgn;
    using namespace rgn_editor;
    using editor_tests::require;
    constexpr float dt = .03125F;
    for (bool braking : {true, false}) {
        stationary_guidance_test::Fixture fixture;
        auto actor = std::move(fixture.actors[fixture.mover]);
        auto definition = fixture.document.actors[fixture.mover];
        actor.controller.braking(braking);
        actor.routeRevision = 1;
        if (braking) {
            actor.velocity = {.5F, 0, 0};
            actor.acceleration = {.25F, 0, 0};
        }
        const auto forecast = buildMotionSchedule(
            actor.controller,
            actor.observedMovement(),
            NavigationMotionScheduleSettings{}.step(dt).steps(2048).hold(.5).brake(braking));
        require(forecast.status == PathStatus::success, "legacy hold forecast");
        auto table = std::make_shared<NavigationReservations>();
        require(table->advance(1, 0) == ReservationStatus::success, "legacy hold clock");
        actor.reservedPoints = forecast.points;
        actor.reservation = NavigationReservationExecution{}.source(table).owner(1, 1).body(
            definition.profile.radius);
        const NavigationReservationRequest request{
            1, definition.profile.radius, actor.reservedPoints};
        require(table->reserveAll(1, std::span{&request, 1}).status == ReservationStatus::success,
                "legacy hold occupation");
        auto budget = std::make_shared<RetainedMemoryBudget>(1U << 22);
        QueryControl control;
        control.memoryBudget = budget;
        auto captured = captureReservedActorContinuation(
            std::span{&actor, 1}, std::span{&definition, 1}, table, dt, .5, 0, control);
        require(captured.status == MovementContinuationStatus::ready, "legacy hold captured");
        LocalAvoidanceSystem solver;
        actor.avoidanceId = *solver.addAgent(actor.position);
        std::array<ActorMotionPublication, 1> staging;
        const auto end = forecast.points.back().seconds + 1;
        double now{};
        while (now < end) {
            const auto next = captured.value->advance(std::span{&actor, 1}, now);
            if (next.status != MovementContinuationStatus::success)
                std::cerr << "hold failure braking=" << braking << " seconds=" << now
                          << " status=" << static_cast<unsigned>(next.status) << '\n';
            require(next.status == MovementContinuationStatus::success,
                    "captured brake keeps occupation past original horizon");
            require(publishActorMotionFrame(std::span{&actor, 1}, staging, solver, solver, dt, 4096)
                            .status
                        == ActorPublicationStatus::success,
                    "legacy hold physical frame");
            captured.value->applied(std::span{&actor, 1});
            if (actor.movement.reachedPathEnd)
                actor.arrived = true;
            now = next.nextSeconds;
        }
        require(actor.velocity == Vec3{} && actor.acceleration == Vec3{}
                    && actor.arrived == !braking && actor.reservedPoints.back().seconds > now,
                "only actual route completion is an arrival; both final occupations survive");
    }
    std::cout << "legacy braking/ordinary tracking holds=2\n";
}
} // namespace braking_hold_test
