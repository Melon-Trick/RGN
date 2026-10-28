#include <rgn/engine/navigation_engine.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>

#include "rgn/engine/navigation_engine_types.h"
#include "rgn/motion/control/navigation_reservation_recovery.h"
#include "rgn/motion/models/navigation_motion_model.h"
#include "rgn/motion/models/navigation_support_state.h"
#include "rgn/navigation/foundation/navigation_action.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/planning/coordination/navigation_reservations.h"
#include "rgn/planning/core/navigation_pathing_types.h"
using namespace rgn;
namespace {
void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
enum class Invalidation {
    none,
    beforeTerminal,
    afterTerminal
};
void invalidateBeforeTerminal(NavigationEngine& engine, Invalidation timing) {
    if (timing == Invalidation::beforeTerminal)
        engine.notifyNavigationChanged({{0, 0, 0}, {10, 4, 4}});
}
void verifyTerminalNotification(NavigationEngine& engine,
                                NavigationEngineAgentHandle agent,
                                const NavigationDrivenForecast& body,
                                Invalidation timing,
                                float dt) {
    if (timing == Invalidation::none)
        return;
    const auto terminal = engine.status(agent);
    const auto statistics = engine.runtimeStats();
    engine.notifyNavigationChanged({{0, 0, 0}, {10, 4, 4}});
    const auto status = engine.status(agent);
    require(status.state == terminal.state && status.pathStatus == terminal.pathStatus
                && status.request == terminal.request && !status.movement.valid,
            "new world notification cannot mask a physically interrupted/failed body");
    const auto next = engine.drive(agent, body, dt);
    require(next.state == terminal.state && next.pathStatus == terminal.pathStatus
                && next.request == terminal.request && !next.movement.valid && !next.driven
                && engine.runtimeStats().automaticRepaths == statistics.automaticRepaths
                && engine.runtimeStats().submittedJobs == statistics.submittedJobs,
            "terminal model observation cannot authorize implicit replan or body integration");
    std::cout << "terminal_world_notification_preserved timing=" << static_cast<int>(timing)
              << " state=" << static_cast<int>(terminal.state) << '\n';
}
void replay(bool reverse,
            bool failed = false,
            bool disturbed = false,
            bool cancelled = false,
            bool catalog = false,
            Invalidation invalidation = Invalidation::none) {
    NavigationEngine engine;
    auto left =
        engine.volume(TriangleSoup{}, {{0, 0, 0}, {4, 4, 4}}, [](auto& b) { b.voxelSize(.5F); });
    auto right =
        engine.volume(TriangleSoup{}, {{6, 0, 0}, {10, 4, 4}}, [](auto& b) { b.voxelSize(.5F); });
    const auto action = NavAction::fromName("test.physical-stop");
    require(
        engine.registerTraversalAction(action, NavigationActionRegistration::external(1, 10, true)),
        "register");
    require(
        engine
            .connect(
                reverse ? right.region : left.region,
                reverse ? left.region : right.region,
                [&](auto& b) {
                    b.at({reverse ? 7.F : 3.F, 2, 2}, {reverse ? 3.F : 7.F, 2, 2}).action(action);
                })
            .has_value(),
        "link");
    const auto agent = engine.agent(
        [&](auto& a) { a.flight().actions({action}).radius(.25F).height(.5F).speed(2); });
    require(agent.has_value(), "agent");
    const float direction = reverse ? -1.F : 1.F;
    const Vec3 start{reverse ? 9.F : 1.F, 2, 2}, goal{reverse ? 1.F : 9.F, 2, 2};
    NavigationDrivenForecast body;
    body.model = std::make_shared<GroundVehicleMotionModel>();
    body.settings.parking();
    body.observed.motion.state.transform.translation = start;
    body.observed.motion.state.transform.forward = {direction, 0, 0};
    body.observed.support = NavigationSupportState::supported;
    body.settings.actions([direction, reverse](const NavigationPendingAction& p,
                                               const NavigationDrivenState& old,
                                               float dt) {
        auto next = old;
        const float speed = old.motion.state.linearVelocity.x * direction;
        const float velocity =
            p.braking ? std::max(0.F, speed - 4 * dt) : std::min(2.F, speed + 4 * dt);
        const float x =
            old.motion.state.transform.translation.x + direction * (speed + velocity) * .5F * dt;
        const bool complete = !p.braking && direction * (x - p.landing.x) >= 0;
        next.motion.state.transform.translation = {complete ? p.landing.x : x, 2, 2};
        next.motion.state.linearVelocity = {direction * velocity, 0, 0};
        next.motion.linearAcceleration = {direction * (velocity - speed) / dt, 0, 0};
        next.observedAcceleration = next.motion.linearAcceleration;
        // A stopped external executor may release throttle and retain full brake.
        // The resumed fitter must leave this equal-cost actuator plateau.
        next.control = {};
        next.control.brake = p.braking ? 1.F : 0.F;
        next.motion.state.gear = 3;
        next.motion.state.engineSpeedRadians = 123;
        next.support = (reverse ? next.motion.state.transform.translation.x <= 3.75F
                                : next.motion.state.transform.translation.x >= 6.25F)
                           ? NavigationSupportState::supported
                           : NavigationSupportState::unsupported;
        const bool interrupted = p.braking && velocity == 0 && next.observedAcceleration == Vec3{};
        return std::optional{NavigationDrivenActionPrediction{next, complete, interrupted}};
    });
    if (!catalog)
        require(engine.navigate(*agent, start, goal).pathStatus == PathStatus::success, "route");
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "clock");
    require(engine.setReservationExecution(
                *agent, NavigationReservationExecution{}.source(table).owner(1, 1).body(.25F)),
            "bind");
    const float dt = .03125F;
    auto recovery =
        NavigationReservationRecoverySettings{}.step(dt).steps(4096).points(10000).hold(2);
    std::array group{NavigationReservationObservation<NavigationEngineAgentHandle>{*agent, {}}};
    group[0].dynamics = body;
    if (catalog) {
        recovery.cbs(NavigationReservationCbsSettings{}.expansions(1000000));
        const std::array goals{goal};
        const auto admitted = engine.navigateReservationCatalog(
            *table, group, goals, NavigationReservationRouteCatalogSettings{}.routes(2), recovery);
        require(admitted.catalog.recovery.status == PathStatus::success
                    && admitted.preparedRoutes > 0,
                "full-state action catalog admission");
    } else
        require(engine.recoverReservations(*table, group, recovery).status == PathStatus::success,
                "initial schedule");
    std::size_t ticks{};
    for (; ticks < 4096; ++ticks) {
        if (engine.pendingAction(*agent)
            && (reverse ? body.observed.motion.state.transform.translation.x <= 4
                        : body.observed.motion.state.transform.translation.x >= 6))
            break;
        const auto frame = engine.drive(*agent, body, dt);
        require(frame.driven && frame.movement.valid, "approach");
        body.observed = frame.driven->next;
        require(table->advance(1, static_cast<double>(ticks + 1) * double(dt))
                    == ReservationStatus::success,
                "advance");
    }
    const auto interruptedRequest = engine.pendingAction(*agent);
    require(interruptedRequest.has_value(), "physical action active");
    const auto elapsed = interruptedRequest->execution.elapsedSeconds;
    auto invalid = body;
    invalid.settings.actions([](const auto&, const auto& state, float) {
        auto stopped = state;
        stopped.motion.state.linearVelocity = {};
        stopped.observedAcceleration = {};
        return std::optional{NavigationDrivenActionPrediction{stopped, false, true}};
    });
    require(!engine.drive(*agent, invalid, dt).movement.valid, "unsolicited interruption rejected");
    require(engine.pendingAction(*agent)->execution.elapsedSeconds == elapsed,
            "rejected interruption preserves action clock");
    require(!engine.completeAction(*agent,
                                   interruptedRequest->execution.id,
                                   interruptedRequest->execution.request,
                                   NavigationActionStatus::interrupted),
            "manual interruption cannot bypass body validation");
    invalid.settings.actions(
        [](const auto&, const auto&, float) -> std::optional<NavigationDrivenActionPrediction> {
            throw std::runtime_error("callback refused");
        });
    bool threw{};
    try {
        static_cast<void>(engine.drive(*agent, invalid, dt));
    } catch (const std::runtime_error&) {
        threw = true;
    }
    require(threw && engine.pendingAction(*agent)->execution.elapsedSeconds == elapsed,
            "callback exception preserves action clock");
    group[0].dynamics = body;
    auto braking = recovery;
    braking.brake();
    auto quota = braking;
    quota.points(2);
    const auto reserved = table->sample(1, 1, table->info().seconds + static_cast<double>(dt));
    require(engine.recoverReservations(*table, group, quota).status == PathStatus::budgetExceeded,
            "interruption quota refuses atomically");
    require(engine.pendingAction(*agent)->execution.elapsedSeconds == elapsed
                && !engine.pendingAction(*agent)->braking,
            "refused forecast preserves action intent and clock");
    require(table->sample(1, 1, table->info().seconds + static_cast<double>(dt)).position
                == reserved.position,
            "refused forecast preserves occupied trajectory");
    require(engine.recoverReservations(*table, group, braking).status == PathStatus::success,
            "interrupt schedule");
    invalid = body;
    invalid.settings.actions([](const auto&, const auto& state, float) {
        return std::optional{NavigationDrivenActionPrediction{state, false, true}};
    });
    require(!engine.drive(*agent, invalid, dt).movement.valid, "moving interruption rejected");
    require(engine.pendingAction(*agent)->execution.elapsedSeconds == elapsed,
            "moving rejection preserves clock");
    const auto preview = engine.drivenReservationTrajectory(*agent,
                                                            body,
                                                            NavigationMotionScheduleSettings{}
                                                                .start(table->info().seconds)
                                                                .step(dt)
                                                                .steps(4096)
                                                                .hold(2)
                                                                .brake());
    require(preview.schedule.status == PathStatus::success, "interrupt forecast");
    invalidateBeforeTerminal(engine, invalidation);
    for (std::size_t i = 0; i < preview.schedule.steps; ++i) {
        if (cancelled && i + 1 == preview.schedule.steps) {
            require(body.canHold() && engine.cancel(*agent),
                    "cancel pending interruption from observed rest");
            const auto cancelledFrame = engine.drive(*agent, body, dt);
            require(!cancelledFrame.driven && !engine.pendingAction(*agent),
                    "cancel invalidates queued interruption without moving the body");
            require(!engine.completeAction(*agent,
                                           interruptedRequest->execution.id,
                                           interruptedRequest->execution.request,
                                           NavigationActionStatus::succeeded),
                    "cancel rejects stale acknowledgement");
            require(engine.unregisterTraversalAction(action), "cancel releases action capacity");
            std::cout << "queued interruption cancelled reverse=" << reverse << '\n';
            return;
        }
        auto live = body;
        if (failed)
            live.settings.actions([predict = body.settings.actionPrediction](
                                      const auto& request, const auto& state, float step) {
                auto proposal = predict(request, state, step);
                if (proposal)
                    proposal->interrupted = false;
                return proposal;
            });
        if (disturbed && i + 1 == preview.schedule.steps) {
            live.observed.motion.state.linearVelocity = {direction * .01F, 0, 0};
            live.observed.observedAcceleration = {direction * .32F, 0, 0};
        }
        const auto frame = engine.drive(*agent, live, dt);
        require(frame.driven && frame.movement.valid, "interrupt live");
        body.observed = frame.driven->next;
        require(body.observed.motion.state.transform.translation
                    == preview.schedule.points[i + 1].position,
                "exact interrupted replay");
        require(table->advance(1, static_cast<double>(++ticks) * double(dt))
                    == ReservationStatus::success,
                "interrupt time");
    }
    if (failed) {
        const auto pending = engine.pendingAction(*agent);
        require(pending && body.canHold(), "failure begins from observed physical rest");
        require(engine.completeAction(*agent,
                                      pending->execution.id,
                                      pending->execution.request,
                                      NavigationActionStatus::failed),
                "host action failure");
        const auto acknowledged = engine.drive(*agent, body, dt);
        require(acknowledged.state == NavigationEngineAgentState::failed && !acknowledged.driven,
                "failed action proposes no invented body");
        require(table->advance(1, static_cast<double>(++ticks) * double(dt))
                    == ReservationStatus::success,
                "failure time");
    }
    require(engine.status(*agent).state
                    == (failed ? NavigationEngineAgentState::failed
                               : NavigationEngineAgentState::cancelled)
                && !engine.pendingAction(*agent),
            "interrupted or failed is not arrival");
    verifyTerminalNotification(engine, *agent, body, invalidation, dt);
    if (disturbed) {
        require(!body.canHold() && body.observed.motion.state.linearVelocity.x == direction * .01F,
                "fresh moving observation cannot acknowledge parked state");
        std::cout << "fresh observation preserved reverse=" << reverse << " failed=" << failed
                  << '\n';
        return;
    }
    require(body.canHold()
                && (reverse ? body.observed.motion.state.transform.translation.x > 3
                            : body.observed.motion.state.transform.translation.x < 7)
                && body.observed.motion.state.gear == 3,
            "physical stop before landing preserves state");
    require(!engine.completeAction(*agent,
                                   interruptedRequest->execution.id,
                                   interruptedRequest->execution.request,
                                   NavigationActionStatus::succeeded),
            "late completion rejected");
    group[0].dynamics = body;
    const auto terminal = engine.status(*agent);
    auto drifting = body;
    drifting.observed.motion.state.linearVelocity = {direction * .1F, 0, 0};
    group[0].dynamics = drifting;
    require(engine.recoverReservations(*table, group, braking).status != PathStatus::success,
            "terminal moving body cannot acquire a stationary hold");
    group[0].dynamics = body;
    require(engine.recoverReservations(*table, group, braking).status == PathStatus::success,
            "terminal full-body stop can renew its reserved hold");
    require(engine.status(*agent).state == terminal.state
                && engine.status(*agent).message == terminal.message,
            "stationary recovery preserves terminal failure or interruption");
    require(engine.unregisterTraversalAction(action), "interruption releases action capacity");
    group[0].dynamics = body;
    const auto replanned =
        catalog
            ? engine
                  .replanReservationCatalog(*table,
                                            group,
                                            NavigationReservationRouteCatalogSettings{}.routes(2),
                                            recovery)
                  .catalog.recovery.status
            : engine.replanReservations(*table, group, recovery).status;
    require(replanned == PathStatus::success, "replan after interruption");
    for (std::size_t i = 0;
         i < 4096 && engine.status(*agent).state != NavigationEngineAgentState::succeeded;
         ++i) {
        const auto frame = engine.drive(*agent, body, dt);
        require(frame.driven && frame.movement.valid, "resumed live");
        body.observed = frame.driven->next;
        require(table->advance(1, static_cast<double>(++ticks) * double(dt))
                    == ReservationStatus::success,
                "resume time");
    }
    require(engine.status(*agent).state == NavigationEngineAgentState::succeeded,
            "arrival after interruption recovery");
    std::cout << "physical interruption before landing and recovery passed reverse=" << reverse
              << " failed=" << failed << " catalog=" << catalog << '\n';
}
} // namespace
int main() {
    try {
        for (bool reverse : {false, true}) {
            replay(reverse);
            replay(reverse, true);
            replay(reverse, false, true);
            replay(reverse, false, false, true);
            replay(reverse, false, false, false, true);
            for (bool failed : {false, true})
                for (auto timing : {Invalidation::beforeTerminal, Invalidation::afterTerminal})
                    replay(reverse, failed, false, false, false, timing);
        }
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
