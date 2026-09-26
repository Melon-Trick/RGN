#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_playback.h>
#include <beyond_the_stars/motion/control/navigation_reserved_traffic.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/planning/coordination/navigation_congestion.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <algorithm>
#include <array>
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
#include "beyond_the_stars/motion/actions/navigation_action_prediction.h"
#include "beyond_the_stars/motion/actions/navigation_action_system.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/motion/control/navigation_reservation_recovery.h"
#include "beyond_the_stars/motion/control/navigation_traffic_arbitration.h"
#include "beyond_the_stars/motion/models/navigation_support_state.h"
#include "beyond_the_stars/navigation/foundation/navigation_action.h"
#include "beyond_the_stars/navigation/foundation/navigation_transform.h"
#include "beyond_the_stars/planning/coordination/navigation_formation.h"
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
void brakingReplay(NavigationEngine& engine,
                   NavigationEngineAgentHandle agent,
                   MovementState state,
                   Vec3 goal,
                   const NavigationMotionScheduleSettings& settings,
                   const std::filesystem::path& output) {
    std::ofstream csv;
    if (!output.empty()) {
        csv.open(output);
        require(static_cast<bool>(csv), "braking CSV output");
        csv << "seconds,x,y,z,observed_x,observed_y,observed_z,speed,braking,action\n"
            << std::setprecision(9);
    }
    require(engine.setReservationExecution(agent, {}), "detach previous reservation");
    require(engine.navigate(agent, state.position, goal).pathStatus == PathStatus::success,
            "braking route");
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "braking clock");
    require(engine.setReservationExecution(
                agent,
                NavigationReservationExecution{}.source(table).owner(1, 77).body(
                    .25F, settings.centerOffset)),
            "braking binding");
    auto recovery =
        NavigationReservationRecoverySettings{}.step(settings.timeStep).steps(2048).hold(2);
    std::array observations{
        NavigationReservationObservation<NavigationEngineAgentHandle>{agent, state}};
    observations[0].prediction(predict);
    auto admitted = engine.recoverReservations(*table, observations, recovery);
    require(admitted.status == PathStatus::success, "braking initial admission");
    bool stopping = false, acknowledgement = false;
    unsigned stops = 0, heldTicks = 0;
    std::size_t forecastTick = 0;
    for (std::size_t tick = 0; tick < 4096; ++tick) {
        require(
            table->advance(1, static_cast<double>(tick) * static_cast<double>(settings.timeStep))
                == ReservationStatus::success,
            "braking execution clock");
        const auto pending = engine.pendingAction(agent);
        if (!stopping
            && ((stops == 0 && tick == 8)
                || (stops == 1 && pending && pending->execution.elapsedSeconds >= .25F))) {
            observations[0].observed = state;
            recovery.brake();
            if (pending) {
                const auto before = table->sample(
                    1,
                    77,
                    (static_cast<double>(tick) * static_cast<double>(settings.timeStep))
                        + static_cast<double>(settings.timeStep));
                observations[0].prediction({});
                require(engine.recoverReservations(*table, observations, recovery).status
                            == PathStatus::invalidRequest,
                        "engaged stop needs host physics");
                require(engine.pendingAction(agent)->execution.elapsedSeconds
                                == pending->execution.elapsedSeconds
                            && table->sample(1,
                                             77,
                                             (static_cast<double>(tick)
                                              * static_cast<double>(settings.timeStep))
                                                 + static_cast<double>(settings.timeStep))
                                       .position
                                   == before.position,
                        "refused stop preserves clock and occupancy");
                observations[0].prediction(predict);
            }
            admitted = engine.recoverReservations(*table, observations, recovery);
            require(admitted.status == PathStatus::success, "composite braking admitted");
            if (pending) {
                require(admitted.schedules[0].terminal.position == pending->landing,
                        "engaged stop finishes at actual supported landing");
                require(engine.pendingAction(agent)->execution.elapsedSeconds
                            == pending->execution.elapsedSeconds,
                        "braking publication preserves live action");
            }
            forecastTick = 0;
            stopping = true;
        }
        NavigationEngineFrame frame;
        if (pending) {
            const auto next = acknowledgement ? NavigationActionPrediction{state, false}
                                              : predict(*pending, state, settings.timeStep);
            frame = engine.updateAction(agent,
                                        pending->execution.id,
                                        pending->execution.request,
                                        state,
                                        next.state,
                                        settings.timeStep);
            require(frame.movement.valid, "braking reserved proposal admitted");
            state = next.state;
            acknowledgement = next.complete;
            if (next.complete)
                require(engine.completeAction(agent,
                                              pending->execution.id,
                                              pending->execution.request,
                                              NavigationActionStatus::succeeded),
                        "braking action acknowledgement");
        } else {
            frame = engine.update(agent, state, settings.timeStep);
            if (frame.movement.valid) {
                state.position += frame.movement.desiredVelocity * settings.timeStep;
                state.velocity = frame.movement.desiredVelocity;
                state.acceleration = frame.movement.desiredAcceleration;
                state.forward = frame.movement.desiredForward;
                state.up = frame.movement.desiredUp;
            }
        }
        require(frame.state != NavigationEngineAgentState::failed, "braking live execution");
        ++forecastTick;
        require(state.position + settings.centerOffset
                    == admitted.schedules[0]
                           .points.at(std::min(forecastTick, admitted.schedules[0].steps))
                           .position,
                "brake/resume forecast exactly matches execution");
        if (csv.is_open()) {
            const auto expected =
                admitted.schedules[0]
                    .points.at(std::min(forecastTick, admitted.schedules[0].steps))
                    .position;
            const auto actual = state.position + settings.centerOffset;
            csv << static_cast<double>(tick + 1) * static_cast<double>(settings.timeStep) << ','
                << expected.x << ',' << expected.y << ',' << expected.z << ',' << actual.x << ','
                << actual.y << ',' << actual.z << ',' << state.velocity.length() << ',' << stopping
                << ',' << pending.has_value() << '\n';
            require(static_cast<bool>(csv), "braking CSV write");
        }
        if (stopping && forecastTick >= admitted.schedules[0].steps) {
            require(state.velocity == Vec3{} && state.acceleration == Vec3{}
                        && !engine.pendingAction(agent)
                        && frame.state == NavigationEngineAgentState::moving,
                    "stopped route retains cursor without reaching destination");
            if (++heldTicks < 8)
                continue;
            heldTicks = 0;
            ++stops;
            stopping = false;
            require(table->advance(
                        1, static_cast<double>(tick + 1) * static_cast<double>(settings.timeStep))
                        == ReservationStatus::success,
                    "resume observation clock");
            observations[0].observed = state;
            recovery.brake(false);
            admitted = engine.recoverReservations(*table, observations, recovery);
            require(admitted.status == PathStatus::success, "composite resume admitted");
            forecastTick = 0;
        }
        if (frame.state == NavigationEngineAgentState::succeeded) {
            require(stops == 2, "approach and engaged stop both exercised");
            return;
        }
    }
    require(false, "braked route must eventually arrive");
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
    require(engine
                .connect(reverse ? right.region : left.region,
                         reverse ? left.region : right.region,
                         [&](auto& b) {
                             b.at(reverse ? Vec3{7, 3.25F, 2} : Vec3{3, 3.25F, 2},
                                  reverse ? Vec3{3, 3.25F, 2} : Vec3{7, 3.25F, 2})
                                 .action(action);
                         })
                .has_value(),
            "alternative action link");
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
    auto schedule = playback->schedule(initial, settings, predict);
    require(schedule.status == PathStatus::success, "composite schedule succeeds");
    auto braking = settings;
    braking.brake();
    const auto stopped = playback->schedule(initial, braking);
    require(stopped.status == PathStatus::success && stopped.terminal.position == initial.position,
            "braking before engagement requires no action predictor");
    require(engine.setBraking(*agent, true), "unreserved braking accepted");
    const auto idle = engine.update(*agent, initial, settings.timeStep);
    require(idle.movement.valid && idle.movement.desiredVelocity == Vec3{}
                && !engine.pendingAction(*agent),
            "braking cannot engage a new action");
    require(engine.setBraking(*agent, false), "unreserved resume accepted");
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
    require(!engine.setBraking(*agent, true), "direct braking cannot bypass reservations");
    const auto recoverySettings = NavigationReservationRecoverySettings{}
                                      .step(settings.timeStep)
                                      .steps(settings.maximumSteps)
                                      .hold(settings.goalHoldSeconds);
    std::array observations{
        NavigationReservationObservation<NavigationEngineAgentHandle>{*agent, initial}};
    observations[0].prediction(predict);
    const auto prepared = engine.recoverReservations(*table, observations, recoverySettings);
    require(prepared.status == PathStatus::success && prepared.schedules.size() == 1,
            "Engine composes initial action reservations");
    require(prepared.schedules[0].points.size() == schedule.points.size(),
            "initial recovery length");
    for (std::size_t tick = 0; tick < schedule.points.size(); ++tick)
        require(prepared.schedules[0].points[tick].position == schedule.points[tick].position,
                "recovery shares the exact full playback forecast");
    const auto replanned = engine.replanReservations(*table, observations, recoverySettings);
    require(replanned.status == PathStatus::success && replanned.schedules.size() == 1,
            "Engine replans uncommitted action route");
    require(replanned.schedules[0].points.size() == schedule.points.size(),
            "replan timeline length");
    for (std::size_t tick = 0; tick < schedule.points.size(); ++tick)
        require(replanned.schedules[0].points[tick].position == schedule.points[tick].position,
                "candidate playback matches installed route exactly");
    const auto formation = NavigationFormationSettings{}.layout(NavigationFormationShape::custom);
    const std::array slots{NavigationFormationSlot{1, reverse ? Vec3{1, 2, 2} : far, 1}};
    const auto previousRequest = engine.status(*agent).request;
    auto refusedObservations = observations;
    refusedObservations[0].prediction(
        [](const auto&, const auto&, float) -> std::optional<NavigationActionPrediction> {
            return {};
        });
    const auto refusedFormation = engine.navigateFormation(
        *table, refusedObservations, NavigationTransform{}, formation, recoverySettings, slots);
    require(refusedFormation.placement.status != PathStatus::success
                && engine.status(*agent).request == previousRequest,
            "formation prediction refusal preserves live request");
    const auto formed = engine.navigateFormation(
        *table, observations, NavigationTransform{}, formation, recoverySettings, slots);
    require(formed.placement.status == PathStatus::success
                && formed.admission.status == PathStatus::success,
            "formation follows composite action route");
    require(formed.admission.schedules[0].points.size() == schedule.points.size(),
            "formation timeline length");
    for (std::size_t tick = 0; tick < schedule.points.size(); ++tick)
        require(formed.admission.schedules[0].points[tick].position
                    == schedule.points[tick].position,
                "formation uses exact same full-route prediction");
    auto congestion = std::make_shared<NavigationCongestion>(
        NavigationCongestionSettings{}.appliesTo(CongestionScope::world));
    require(congestion->advance({navigation_domains::volume, 91, 1}, 0)
                && engine.setCongestion(congestion),
            "composite traffic capture");
    if (twoActions)
        require(congestion->observe(1, {{2.5F, 1.5F, 1}, {7.5F, 2.5F, 3}}, 100),
                "pressure on lower action approach");
    const auto compared = engine.reconsiderReservations(
        *table,
        observations,
        NavigationTrafficSettings{}.prediction(settings.timeStep, settings.maximumSteps),
        recoverySettings);
    require(compared.traffic.status == PathStatus::success
                && compared.traffic.decision
                       == (twoActions ? NavigationTrafficDecision::replaced
                                      : NavigationTrafficDecision::retained)
                && compared.current.schedules.size() == 1
                && compared.candidate.schedules.size() == 1,
            "composite traffic retains equal routes and replaces congested alternatives");
    require(compared.current.schedules[0].points.size() == schedule.points.size(),
            "traffic accounts for the complete action route");
    if (twoActions) {
        require(compared.traffic.candidateSeconds < compared.traffic.currentSeconds,
                "replacement improves physical traffic score");
        schedule = compared.candidate.schedules[0];
    }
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
                require(table->advance(
                            1, static_cast<double>(i + 1) * static_cast<double>(settings.timeStep))
                            == ReservationStatus::success,
                        "recovery observation clock");
                observations[0].observed = state;
                const auto before = engine.pendingAction(*agent);
                require(engine.replanReservations(*table, observations, recoverySettings).status
                            == PathStatus::invalidRequest,
                        "engaged action cannot be replaced midair");
                const auto recovered =
                    engine.recoverReservations(*table, observations, recoverySettings);
                require(recovered.status == PathStatus::success, "Engine resumes an active action");
                require(recovered.schedules[0].points.size() == future.points.size(),
                        "recovered suffix length");
                for (std::size_t tick = 0; tick < future.points.size(); ++tick)
                    require(recovered.schedules[0].points[tick].position
                                == future.points[tick].position,
                            "recovered action keeps exact future");
                require(engine.pendingAction(*agent)->execution.elapsedSeconds
                            == before->execution.elapsedSeconds,
                        "recovery cannot advance the live action clock");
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
    brakingReplay(engine,
                  *agent,
                  initial,
                  reverse ? Vec3{1, 2, 2} : far,
                  settings,
                  output.empty() ? std::filesystem::path{}
                                 : output
                                       / (std::string(twoActions ? "braking-double-" : "braking-")
                                          + (reverse ? "reverse.csv" : "forward.csv")));
    std::cout << "reverse=" << reverse << " actions=" << (twoActions ? 2 : 1)
              << " exact_ticks=" << schedule.steps << '\n';
}
void groupAtomicity() {
    NavigationEngine engine;
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "group clock");
    const auto action = NavAction::fromName("test.group-transfer");
    require(
        engine.registerTraversalAction(action, NavigationActionRegistration::external(2, 10, true)),
        "group action");
    std::array<NavigationReservationObservation<NavigationEngineAgentHandle>, 2> observations;
    for (std::size_t i = 0; i < observations.size(); ++i) {
        const float y = static_cast<float>(i) * 8;
        const auto left = engine.volume(
            TriangleSoup{}, {{0, y, 0}, {4, y + 4, 4}}, [](auto& b) { b.voxelSize(.5F); });
        const auto right = engine.volume(
            TriangleSoup{}, {{6, y, 0}, {10, y + 4, 4}}, [](auto& b) { b.voxelSize(.5F); });
        require(left && right, "group regions");
        require(engine
                    .connect(left.region,
                             right.region,
                             [&](auto& b) { b.at({3, y + 2, 2}, {7, y + 2, 2}).action(action); })
                    .has_value(),
                "group link");
        const auto agent = engine.agent([&](auto& a) {
            a.flight().actions({action}).radius(.25F).height(.5F).speed(2).reservations(
                NavigationReservationExecution{}.source(table).owner(1, i + 1).body(.25F));
        });
        require(agent.has_value(), "group agent");
        observations[i].agent = *agent;
        observations[i].observed.position = {1, y + 2, 2};
        observations[i].observed.support = NavigationSupportState::supported;
        observations[i].prediction(predict);
        require(engine.navigate(*agent, observations[i].observed.position, {9, y + 2, 2}).pathStatus
                    == PathStatus::success,
                "group route");
    }
    const auto settings = NavigationReservationRecoverySettings{}.step(.03125F).steps(2048).hold(2);
    const auto success = engine.recoverReservations(*table, observations, settings);
    require(success.status == PathStatus::success && success.schedules.size() == 2,
            "two action routes admitted");
    const auto unchanged = [&] {
        for (std::size_t i = 0; i < observations.size(); ++i) {
            require(engine.status(observations[i].agent).state == NavigationEngineAgentState::moving
                        && !engine.pendingAction(observations[i].agent),
                    "failure preserves live cursors");
            for (const auto& point : success.schedules[i].points)
                require(table->sample(1, i + 1, point.seconds).position == point.position,
                        "failure preserves every published knot of both agents");
        }
    };
    auto brakingQuota = settings;
    brakingQuota.brake().points(5);
    require(engine.recoverReservations(*table, observations, brakingQuota).status
                == PathStatus::budgetExceeded,
            "insufficient second stop quota rejects whole group");
    unchanged();
    observations[1].prediction({});
    const auto refused = engine.recoverReservations(*table, observations, settings);
    require(refused.status == PathStatus::invalidRequest && refused.failedAgent == 1,
            "second host refusal rejects whole group");
    unchanged();
    require(engine.replanReservations(*table, observations, settings).status
                == PathStatus::invalidRequest,
            "missing second predictor rejects candidate group");
    unchanged();
    observations[1].prediction(
        [](const auto&, const auto&, float) -> std::optional<NavigationActionPrediction> {
            throw std::runtime_error("group prediction sentinel");
        });
    try {
        static_cast<void>(engine.recoverReservations(*table, observations, settings));
        require(false, "group exception swallowed");
    } catch (const std::runtime_error& error) {
        require(std::string_view(error.what()) == "group prediction sentinel",
                "group exception preserved");
    }
    unchanged();
    observations[1].prediction(predict);
    const auto replanned = engine.replanReservations(*table, observations, settings);
    require(replanned.status == PathStatus::success,
            "two composite candidate routes published together");
    unchanged();
    const auto formation = NavigationFormationSettings{}.layout(NavigationFormationShape::custom);
    const std::array slots{NavigationFormationSlot{1, {9, 2, 2}, 1},
                           NavigationFormationSlot{2, {9, 10, 2}, 1}};
    observations[1].prediction({});
    require(engine.navigateFormation(
                      *table, observations, NavigationTransform{}, formation, settings, slots)
                    .placement.status
                != PathStatus::success,
            "second formation predictor missing refuses group");
    unchanged();
    observations[1].prediction(predict);
    const auto formed = engine.navigateFormation(
        *table, observations, NavigationTransform{}, formation, settings, slots);
    require(formed.placement.status == PathStatus::success
                && formed.admission.status == PathStatus::success
                && formed.placement.assignments.size() == 2,
            "two composite formation members admitted");
    unchanged();
    auto quota = settings;
    quota.points(success.schedules[0].points.size() + 2);
    require(engine.recoverReservations(*table, observations, quota).status
                == PathStatus::budgetExceeded,
            "second forecast shares group quota");
    unchanged();
    const std::array goals{Vec3{8, 2, 2}, Vec3{8, 10, 2}};
    const auto oldRequest = engine.status(observations[0].agent).request;
    observations[1].prediction({});
    require(engine.navigateReservations(*table, observations, goals, settings).status
                == PathStatus::invalidRequest,
            "new goals cannot publish a partially predictable group");
    require(engine.status(observations[0].agent).request == oldRequest
                && engine.status(observations[0].agent).destination == Vec3{9, 2, 2},
            "failed new goals preserve request identities and destination queue");
    unchanged();
    observations[1].prediction(predict);
    const auto redirected = engine.navigateReservations(*table, observations, goals, settings);
    require(redirected.status == PathStatus::success, "new composite goals admitted atomically");
    for (std::size_t i = 0; i < observations.size(); ++i)
        require(engine.status(observations[i].agent).destination == goals[i], "new goal published");
    require(engine.status(observations[0].agent).request != oldRequest,
            "new request identity published");
    std::cout << "group: complete forecasts, second-agent refusal/exception/budget preserve both "
                 "routes\n";
}
} // namespace
int main(int argc, char* argv[]) {
    try {
        const auto output = argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::path{};
        groupAtomicity();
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
