#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_playback.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "beyond_the_stars/engine/navigation_engine_types.h"
#include "beyond_the_stars/motion/actions/navigation_action_system.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/motion/models/navigation_support_state.h"
#include "beyond_the_stars/navigation/foundation/navigation_action.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"

using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
NavigationActionPrediction
predict(const NavigationPendingAction& action, const MovementState& observed, float dt) {
    // Host fixture: constant-speed transfer from the actual observation, followed by an
    // explicit inelastic supported landing. Never snap to the nominal takeoff anchor.
    const auto delta = action.landing - observed.position;
    const auto separation = delta.length();
    const bool landed = separation <= 4.F * dt;
    auto next = observed;
    next.position = landed ? action.landing : observed.position + delta * (4.F * dt / separation);
    next.velocity = landed ? Vec3{} : (next.position - observed.position) / dt;
    next.acceleration = {};
    next.support = landed ? NavigationSupportState::supported : NavigationSupportState::unsupported;
    return {next, landed};
}
void exercise(bool reverse, bool twoActions, const std::filesystem::path& output) {
    NavigationEngine engine;
    const auto left =
        engine.volume(TriangleSoup{}, {{0, 0, 0}, {4, 4, 4}}, [](auto& b) { b.voxelSize(.5F); });
    const auto right =
        engine.volume(TriangleSoup{}, {{6, 0, 0}, {10, 4, 4}}, [](auto& b) { b.voxelSize(.5F); });
    require(left && right, "regions");
    const auto action = NavAction::fromName("test.forecast-flight");
    require(
        engine.registerTraversalAction(action, NavigationActionRegistration::external(2, 10, true)),
        "registration");
    require(engine
                .connect(reverse ? right.region : left.region,
                         reverse ? left.region : right.region,
                         [&](auto& b) {
                             b.at(reverse ? Vec3{7, 2, 2} : Vec3{3, 2, 2},
                                  reverse ? Vec3{3, 2, 2} : Vec3{7, 2, 2})
                                 .action(action);
                         })
                .has_value(),
            "link");
    if (twoActions) {
        const auto third = engine.volume(
            TriangleSoup{}, {{12, 0, 0}, {16, 4, 4}}, [](auto& b) { b.voxelSize(.5F); });
        require(static_cast<bool>(third), "third region");
        require(engine
                    .connect(reverse ? third.region : right.region,
                             reverse ? right.region : third.region,
                             [&](auto& b) {
                                 b.at(reverse ? Vec3{13, 2, 2} : Vec3{9, 2, 2},
                                      reverse ? Vec3{9, 2, 2} : Vec3{13, 2, 2})
                                     .action(action);
                             })
                    .has_value(),
                "second link");
    }
    const auto agent = engine.agent(
        [&](auto& a) { a.flight().actions({action}).radius(.25F).height(.5F).speed(2); });
    require(agent.has_value(), "agent");
    MovementState initial;
    const Vec3 far = twoActions ? Vec3{15, 2, 2} : Vec3{9, 2, 2};
    initial.position = reverse ? far : Vec3{1, 2, 2};
    initial.support = NavigationSupportState::supported;
    require(engine.navigate(*agent, initial.position, reverse ? Vec3{1, 2, 2} : far).pathStatus
                == PathStatus::success,
            "route");
    auto playback = engine.snapshotPlayback(*agent);
    require(static_cast<bool>(playback), "capture");
    const auto settings =
        NavigationMotionScheduleSettings{}.step(.03125F).steps(2048).hold(2).offset({0, 0, .25F});
    require(playback->schedule(initial, settings).status == PathStatus::invalidRequest,
            "missing action physics refused");
    const auto schedule = playback->schedule(initial, settings, predict);
    require(schedule.status == PathStatus::success, "composite schedule succeeds");
    auto braking = settings;
    braking.brake();
    require(playback->schedule(initial, braking, predict).status == PathStatus::invalidRequest,
            "action braking requires a dedicated physical model");
    require(playback->status().state == NavigationEngineAgentState::moving
                && !playback->pendingAction(),
            "forecast preserves source cursor");
    require(schedule.terminal.velocity == Vec3{} && schedule.terminal.acceleration == Vec3{},
            "actual terminal rest");
    auto shortBudget = settings;
    shortBudget.steps(1);
    const auto limited = playback->schedule(initial, shortBudget, predict);
    require(limited.status == PathStatus::budgetExceeded && limited.points.empty(),
            "budget exposes no partial reservation");
    const auto rejected = playback->schedule(
        initial,
        settings,
        [](const auto&, const auto&, float) -> std::optional<NavigationActionPrediction> {
            return {};
        });
    require(rejected.status == PathStatus::invalidRequest && rejected.points.empty(),
            "host collision refusal exposes no schedule");
    const auto unsupportedLanding = playback->schedule(
        initial, settings, [](const auto& action, const auto& observed, float dt) {
            auto result = predict(action, observed, dt);
            result.state.support = NavigationSupportState::unsupported;
            return std::optional{result};
        });
    require(unsupportedLanding.status == PathStatus::noPath && unsupportedLanding.points.empty(),
            "completion cannot invent supported landing");
    try {
        static_cast<void>(playback->schedule(
            initial,
            settings,
            [](const auto&, const auto&, float) -> std::optional<NavigationActionPrediction> {
                throw std::runtime_error("host-prediction-failed");
            }));
        require(false, "host exception must escape");
    } catch (const std::runtime_error& error) {
        require(std::string_view(error.what()) == "host-prediction-failed",
                "original host failure");
    }
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "table clock");
    require(table->reserve(1, 42, .3F, schedule.points).status == ReservationStatus::success,
            "admission");
    require(engine.setReservationExecution(
                *agent,
                NavigationReservationExecution{}.source(table).owner(1, 42).body(
                    .25F, settings.centerOffset)),
            "binding");
    auto state = initial;
    std::vector<Vec3> observedPositions{initial.position + settings.centerOffset};
    bool acknowledgement{};
    for (std::size_t i = 0; i < schedule.steps; ++i) {
        require(table->advance(1, static_cast<double>(i) * static_cast<double>(settings.timeStep))
                    == ReservationStatus::success,
                "tick clock");
        NavigationEngineFrame frame;
        if (const auto pending = engine.pendingAction(*agent)) {
            auto next = acknowledgement ? NavigationActionPrediction{state, false}
                                        : predict(*pending, state, settings.timeStep);
            frame = engine.updateAction(*agent,
                                        pending->execution.id,
                                        pending->execution.request,
                                        state,
                                        next.state,
                                        settings.timeStep);
            require(frame.movement.valid, "reserved proposal admitted");
            state = next.state;
            acknowledgement = next.complete;
            if (pending->execution.elapsedSeconds == .25F) {
                auto midair = engine.snapshotPlayback(*agent);
                require(static_cast<bool>(midair), "midair capture");
                const auto future = midair->schedule(state, settings, predict);
                require(future.status == PathStatus::success, "midair forecast");
                require(future.points.size() == schedule.points.size() - i - 1,
                        "midair timeline length");
                for (std::size_t tick = 0; tick < future.points.size(); ++tick)
                    require(future.points[tick].position == schedule.points[i + 1 + tick].position,
                            "midair capture preserves complete future path");
            }

            if (next.complete) {
                require(engine.completeAction(*agent,
                                              pending->execution.id,
                                              pending->execution.request,
                                              NavigationActionStatus::succeeded),
                        "acknowledgement");
                auto acknowledged = engine.snapshotPlayback(*agent);
                require(static_cast<bool>(acknowledged), "queued acknowledgement snapshot");
                require(acknowledged
                                ->schedule(state,
                                           settings,
                                           twoActions ? NavigationActionPredictor{predict}
                                                      : NavigationActionPredictor{})
                                .status
                            == PathStatus::success,
                        "queued acknowledgement requires no second action prediction");
            }
        } else {
            frame = engine.update(*agent, state, settings.timeStep);
            if (frame.movement.valid) {
                state.position += frame.movement.desiredVelocity * settings.timeStep;
                state.velocity = frame.movement.desiredVelocity;
                state.acceleration = frame.movement.desiredAcceleration;
                state.forward = frame.movement.desiredForward;
                state.up = frame.movement.desiredUp;
            }
        }
        require(frame.state != NavigationEngineAgentState::failed, "live playback");
        require(state.position + settings.centerOffset == schedule.points.at(i + 1).position,
                "forecast exactly matches reserved live playback");
        observedPositions.push_back(state.position + settings.centerOffset);
    }
    require(engine.status(*agent).state == NavigationEngineAgentState::succeeded, "live arrival");
    if (!output.empty()) {
        std::ofstream csv(output
                          / (std::string(twoActions ? "playback-double-" : "playback-")
                             + (reverse ? "reverse.csv" : "forward.csv")));
        require(static_cast<bool>(csv), "CSV output");
        csv << "seconds,x,y,z,observed_x,observed_y,observed_z\n" << std::setprecision(9);
        for (std::size_t i = 0; i < observedPositions.size(); ++i) {
            const auto& point = schedule.points[i];
            const auto& observed = observedPositions[i];
            csv << point.seconds << ',' << point.position.x << ',' << point.position.y << ','
                << point.position.z << ',' << observed.x << ',' << observed.y << ',' << observed.z
                << '\n';
        }
        require(static_cast<bool>(csv), "CSV write");
    }
    std::cout << "reverse=" << reverse << " actions=" << (twoActions ? 2 : 1)
              << " exact_ticks=" << schedule.steps << '\n';
}
} // namespace
int main(int argc, char* argv[]) {
    try {
        const auto output = argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::path{};
        for (bool twoActions : {false, true}) {
            exercise(false, twoActions, output);
            exercise(true, twoActions, output);
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
