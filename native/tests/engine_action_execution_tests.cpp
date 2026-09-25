#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>
#include <beyond_the_stars/motion/models/navigation_support_state.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/incremental/navigation_domain_routes.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

#include "beyond_the_stars/planning/incremental/navigation_incremental_routes.h"
using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
constexpr float dt = .03125F;
struct Tick {
    MovementState before, after;
    bool action{}, acknowledge{};
    NavigationEngineAgentState status{};
};
void exercise(bool reverse, const std::shared_ptr<NavigationDomainRoutes>& retained = {}) {
    NavigationEngine engine;
    const auto left =
        engine.volume(TriangleSoup{}, {{0, 0, 0}, {4, 4, 4}}, [](auto& v) { v.voxelSize(.5F); });
    const auto right =
        engine.volume(TriangleSoup{}, {{6, 0, 0}, {10, 4, 4}}, [](auto& v) { v.voxelSize(.5F); });
    require(left && right, "regions");
    const auto action = NavAction::fromName("test.reserved-external-flight");
    require(
        engine.registerTraversalAction(action, NavigationActionRegistration::external(2, 10, true)),
        "external action");
    require(engine
                .connect(reverse ? right.region : left.region,
                         reverse ? left.region : right.region,
                         [&](auto& link) {
                             link.at(reverse ? Vec3{7, 2, 2} : Vec3{3, 2, 2},
                                     reverse ? Vec3{3, 2, 2} : Vec3{7, 2, 2})
                                 .action(action);
                         })
                .has_value(),
            "link");
    const auto create = [&] {
        return engine.agent(
            [&](auto& a) { a.flight().actions({action}).radius(.25F).height(.5F).speed(2); });
    };
    const auto baseline = create();
    require(baseline.has_value(), "baseline");
    MovementState initial;
    initial.position = reverse ? Vec3{9, 2, 2} : Vec3{1, 2, 2};
    initial.support = NavigationSupportState::supported;
    const Vec3 goal = reverse ? Vec3{1, 2, 2} : Vec3{9, 2, 2};
    require(engine.navigate(*baseline, initial.position, goal).pathStatus == PathStatus::success,
            "route");
    std::vector<Tick> ticks;
    std::vector<NavigationTimedPoint> points{{initial.position, 0}};
    auto state = initial;
    int phase = 0;
    for (int i = 0; i < 2048; ++i) {
        Tick tick;
        tick.before = state;
        NavigationEngineFrame frame;
        if (const auto pending = engine.pendingAction(*baseline)) {
            tick.action = true;
            tick.acknowledge = phase == 32;
            auto next = state;
            if (tick.acknowledge) {
                require(engine.completeAction(*baseline,
                                              pending->execution.id,
                                              pending->execution.request,
                                              NavigationActionStatus::succeeded),
                        "ack");
            } else {
                ++phase;
                next.position =
                    pending->takeoff
                    + (pending->landing - pending->takeoff) * (static_cast<float>(phase) / 32);
                next.velocity = phase == 32 ? Vec3{} : (next.position - state.position) / dt;
                next.acceleration = {};
                next.support = phase == 32 ? NavigationSupportState::supported
                                           : NavigationSupportState::unsupported;
            }
            frame = engine.updateAction(
                *baseline, pending->execution.id, pending->execution.request, state, next, dt);
            require(frame.movement.valid, "baseline host proposal");
            state = next;
        } else {
            frame = engine.update(*baseline, state, dt);
            require(frame.state != NavigationEngineAgentState::failed, frame.message.c_str());
            if (frame.movement.valid) {
                state.position += frame.movement.desiredVelocity * dt;
                state.velocity = frame.movement.desiredVelocity;
                state.acceleration = frame.movement.desiredAcceleration;
            }
        }
        tick.after = state;
        tick.status = frame.state;
        ticks.push_back(tick);
        points.push_back({state.position, static_cast<double>(ticks.size()) * dt});
        if (frame.state == NavigationEngineAgentState::succeeded)
            break;
    }
    require(ticks.back().status == NavigationEngineAgentState::succeeded && phase == 32,
            "baseline completes physical action and route");
    points.push_back({state.position, points.back().seconds + 2});
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "clock");
    require(table->reserve(1, 42, .3F, points).status == ReservationStatus::success,
            "forecast admitted");
    const auto guarded = create();
    require(guarded.has_value(), "guarded");
    require(engine.setRetainedRouting(*guarded, retained), "retained guarded fine routing");
    require(engine.navigate(*guarded, initial.position, goal).pathStatus == PathStatus::success,
            "guarded route");
    require(engine.setReservationExecution(
                *guarded, NavigationReservationExecution{}.source(table).owner(1, 42).body(.25F)),
            "attach to composite route");
    state = initial;
    for (std::size_t i = 0; i < ticks.size(); ++i) {
        const auto& tick = ticks[i];
        require(table->advance(1, static_cast<double>(i) * dt) == ReservationStatus::success,
                "tick clock");
        NavigationEngineFrame frame;
        if (tick.action) {
            const auto pending = engine.pendingAction(*guarded);
            require(pending.has_value(), "same action tick");
            if (tick.acknowledge)
                require(engine.completeAction(*guarded,
                                              pending->execution.id,
                                              pending->execution.request,
                                              NavigationActionStatus::succeeded),
                        "queued ack");
            const auto unchanged = engine.update(*guarded, state, dt);
            require(!unchanged.movement.valid
                        && engine.pendingAction(*guarded)->execution.elapsedSeconds
                               == pending->execution.elapsedSeconds,
                    "ordinary update cannot advance reserved action");
            auto outside = tick.after;
            outside.position.y += 100;
            const auto refused = engine.updateAction(
                *guarded, pending->execution.id, pending->execution.request, state, outside, dt);
            require(!refused.movement.valid
                        && engine.pendingAction(*guarded)->execution.elapsedSeconds
                               == pending->execution.elapsedSeconds,
                    "rejected proposal preserves clock and queued acknowledgement");
            const auto stale = engine.updateAction(*guarded,
                                                   pending->execution.id + 1,
                                                   pending->execution.request,
                                                   state,
                                                   tick.after,
                                                   dt);
            require(!stale.movement.valid
                        && engine.pendingAction(*guarded)->execution.id == pending->execution.id,
                    "stale identity cannot consume action");
            frame = engine.updateAction(
                *guarded, pending->execution.id, pending->execution.request, state, tick.after, dt);
            require(frame.movement.valid, "reserved host proposal accepted");
            state = tick.after;
        } else {
            frame = engine.update(*guarded, state, dt);
            require(frame.state != NavigationEngineAgentState::failed, frame.message.c_str());
            if (frame.movement.valid) {
                state.position += frame.movement.desiredVelocity * dt;
                state.velocity = frame.movement.desiredVelocity;
                state.acceleration = frame.movement.desiredAcceleration;
            }
        }
        require(state.position == tick.after.position && state.velocity == tick.after.velocity
                    && frame.state == tick.status,
                "reserved route exactly matches ordinary host playback");
    }
    require(engine.status(*guarded).state == NavigationEngineAgentState::succeeded
                && table->info().agents == 1,
            "arrival preserves occupied goal");
    require(engine.unregisterTraversalAction(action), "replace completed registration");
    int factories = 0;
    NavigationActionRegistration callback;
    callback.factory = [&] {
        ++factories;
        return std::unique_ptr<INavigationActionHandler>{};
    };
    require(engine.registerTraversalAction(action, callback), "callback registration");
    const double callbackStart = table->info().seconds;
    for (auto& point : points)
        point.seconds += callbackStart;
    require(table->advance(2, callbackStart) == ReservationStatus::success, "new generation");
    require(table->reserve(2, 42, .3F, points).status == ReservationStatus::success,
            "same scheduled route");
    require(engine.setReservationExecution(
                *guarded, NavigationReservationExecution{}.source(table).owner(2, 42).body(.25F)),
            "new binding generation");
    require(engine.navigate(*guarded, initial.position, goal).pathStatus == PathStatus::success,
            "callback route");
    state = initial;
    bool refusedCallback = false;
    for (std::size_t i = 0; i < ticks.size(); ++i) {
        require(table->advance(2, callbackStart + static_cast<double>(i) * dt)
                    == ReservationStatus::success,
                "callback clock");
        const auto frame = engine.update(*guarded, state, dt);
        if (frame.state == NavigationEngineAgentState::failed) {
            refusedCallback = true;
            require(frame.pathStatus == PathStatus::invalidRequest, "explicit callback refusal");
            break;
        }
        if (frame.movement.valid) {
            state.position += frame.movement.desiredVelocity * dt;
            state.velocity = frame.movement.desiredVelocity;
            state.acceleration = frame.movement.desiredAcceleration;
        }
    }
    require(refusedCallback && factories == 0 && !engine.pendingAction(*guarded),
            "reserved route never invokes real callback side effects");
    std::cout << "reverse=" << reverse << " steps=" << ticks.size()
              << " actions=1 rejected_proposals=33\n";
}
} // namespace
int main() {
    try {
        exercise(false);
        exercise(true);
        for (const auto algorithm :
             {IncrementalAlgorithm::reverseLpa, IncrementalAlgorithm::dStarLite})
            for (bool flow : {false, true}) {
                auto retained = std::make_shared<NavigationDomainRoutes>(
                    NavigationIncrementalSettings{}.strategy(algorithm), flow);
                exercise(false, retained);
                exercise(true, retained);
            }
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
