#include <rgn/engine/navigation_engine.h>
#include <rgn/motion/control/navigation_reserved_traffic.h>
#include <rgn/motion/control/traffic/schedule_score.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/planning/coordination/navigation_congestion.h>
#include <rgn/world/volume/volume.h>

#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <exception>
#include <initializer_list>
#include <iostream>
#include <memory>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "rgn/engine/navigation_engine_types.h"
#include "rgn/motion/actions/navigation_action_system.h"
#include "rgn/motion/agent/agent_profile.h"
#include "rgn/motion/control/movement_controller.h"
#include "rgn/motion/control/navigation_reservation_recovery.h"
#include "rgn/motion/control/navigation_traffic_arbitration.h"
#include "rgn/navigation/foundation/navigation_domain.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/planning/coordination/navigation_reservations.h"
#include "rgn/planning/core/navigation_pathing_types.h"
#include "rgn/planning/core/navigation_query_policy.h"
#include "rgn/planning/core/query_options.h"
#include "rgn/world/geometry/trajectory_constraint.h"
#include "swept_sphere_contract.h"

using namespace rgn;
namespace {
constexpr float dt = .03125F;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void provenance() {
    const std::array points{NavigationTimedPoint{{0, 0, 0}, 0},
                            NavigationTimedPoint{{1, 0, 0}, 1},
                            NavigationTimedPoint{{2, 0, 0}, 2},
                            NavigationTimedPoint{{2, 0, 0}, 3}};
    const std::array stamps{TrajectoryConstraintStamp{navigation_domains::ground, 11, 1},
                            TrajectoryConstraintStamp{navigation_domains::volume, 22, 2},
                            TrajectoryConstraintStamp{navigation_domains::volume, 22, 2}};
    NavigationQueryCallbacks policy;
    policy.traversalCost([](const auto& context) {
        const bool first = context.from.x < 1;
        require(context.source == (first ? 11U : 22U) && context.revision == (first ? 1U : 2U)
                    && context.domain
                           == (first ? navigation_domains::ground : navigation_domains::volume),
                "edge keeps its actual source, revision and domain");
        return 1.F;
    });
    double seconds{};
    require(motion_detail::scoreTrafficSchedule({points, {}, 1, {}, stamps}, policy, {}, seconds)
                    == PathStatus::success
                && seconds == 5,
            "composite provenance and arrival cost");
    const std::array delayed{NavigationTimedPoint{{0, 0, 0}, 0},
                             NavigationTimedPoint{{0, 0, 0}, 2},
                             NavigationTimedPoint{{1, 0, 0}, 3},
                             NavigationTimedPoint{{2, 0, 0}, 4},
                             NavigationTimedPoint{{2, 0, 0}, 5}};
    require(motion_detail::scoreTrafficSchedule({delayed, {}, 1, {}, stamps}, policy, {}, seconds)
                    == PathStatus::success
                && seconds == 8,
            "departure delay inherits first provenance");
    require(motion_detail::scoreTrafficSchedule(
                {points, {}, 1, {}, std::span(stamps).first(1)}, policy, {}, seconds)
                == PathStatus::invalidRequest,
            "truncated provenance refused");
}
MovementController controller(const std::shared_ptr<const TrajectoryConstraint>& constraint,
                              std::initializer_list<Vec3> points) {
    NavigationAgentProfile profile;
    profile.radius = .25F;
    profile.maximumSpeed = 3;
    MovementController result(profile);
    Path path;
    for (const auto point : points)
        path.points.push_back({point});
    require(result.setMotionPlan(MotionPlan::buildConstrained(path, constraint, profile.radius)),
            "physical route");
    return result;
}
void scenario(bool reverse) {
    const auto volume = Volume::empty({{-12, -8, -3}, {12, 8, 3}}, {.5F, 0});
    require(static_cast<bool>(volume), "volume");
    auto constraint =
        std::make_shared<VolumeTrajectoryConstraint>(volume.volume->immutableSnapshot());
    const float sign = reverse ? -1.F : 1.F;
    std::array current{controller(constraint, {{-8 * sign, -2, 0}, {8 * sign, -2, 0}}),
                       controller(constraint, {{-8 * sign, 2, 0}, {8 * sign, 2, 0}})};
    std::array candidate{
        controller(constraint,
                   {{-8 * sign, -2, 0}, {-3 * sign, -5, 0}, {3 * sign, -5, 0}, {8 * sign, -2, 0}}),
        controller(constraint,
                   {{-8 * sign, 2, 0}, {-3 * sign, 5, 0}, {3 * sign, 5, 0}, {8 * sign, 2, 0}})};
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "clock");
    const std::array thirdParty{NavigationTimedPoint{{0, 0, 0}, 0},
                                NavigationTimedPoint{{0, 0, 0}, 200}};
    require(table->reserve(1, 99, .5F, thirdParty).status == ReservationStatus::success,
            "third party");
    std::array<NavigationReservedTrafficAgent, 2> agents;
    for (std::size_t i = 0; i < agents.size(); ++i) {
        agents[i].current = &current[i];
        agents[i].candidate = &candidate[i];
        agents[i].observed.position = current[i].path().points.front().position;
        agents[i].execution.source(table).owner(1, i + 1).body(.5F);
    }
    NavigationCongestion congestion(NavigationCongestionSettings{}
                                        .appliesTo(CongestionScope::world)
                                        .blend(1)
                                        .hysteresis(0)
                                        .penalty(100));
    require(congestion.advance(constraint->stamp(), 0)
                && congestion.observe(1, {{-3, -3, -3}, {3, 3, 3}}, 30),
            "traffic");
    const auto traffic = congestion.capture();
    auto settings = NavigationTrafficSettings{}.prediction(dt, 2048).gain(.1, .01);
    auto recovery =
        NavigationReservationRecoverySettings{}.step(dt).steps(2048).points(10000).delay().orders(
            2);
    auto result = compareReservedTraffic(*table, agents, *traffic, settings, recovery);
    require(result.traffic.decision == NavigationTrafficDecision::replaced
                && result.candidate.status == PathStatus::success
                && result.traffic.candidateSeconds < result.traffic.currentSeconds,
            "joint physical forecasts prefer avoiding congestion");
    std::vector<NavigationPreparedTrafficAgent> prepared;
    for (std::size_t i = 0; i < agents.size(); ++i) {
        const auto& agent = agents[i];
        const auto preview =
            NavigationMotionScheduleSettings{}.step(dt).steps(2048).hold(recovery.goalHoldSeconds);
        NavigationPreparedTrafficAgent input;
        input.current = {agent.execution,
                         agent.observed,
                         buildMotionSchedule(current[i], agent.observed, preview),
                         true};
        input.candidate = {agent.execution,
                           agent.observed,
                           buildMotionSchedule(candidate[i], agent.observed, preview),
                           true};
        input.currentStamps.assign(input.current.schedule.points.size() - 1, constraint->stamp());
        input.candidateStamps.assign(input.candidate.schedule.points.size() - 1,
                                     constraint->stamp());
        input.maximumSpeed = current[i].agent().maximumSpeed;
        input.currentDestination = current[i].path().points.back().position;
        input.candidateDestination = candidate[i].path().points.back().position;
        prepared.push_back(std::move(input));
    }
    const auto compared =
        comparePreparedReservedTraffic(*table, prepared, *traffic, settings, recovery);
    require(compared.traffic.decision == result.traffic.decision
                && compared.traffic.currentSeconds == result.traffic.currentSeconds
                && compared.traffic.candidateSeconds == result.traffic.candidateSeconds
                && compared.traffic.forecastSteps == result.traffic.forecastSteps,
            "prepared and controller comparisons share exact scores and admission");
    auto insufficient = recovery;
    insufficient.points(2);
    require(comparePreparedReservedTraffic(*table, prepared, *traffic, settings, insufficient)
                    .traffic.status
                == PathStatus::budgetExceeded,
            "prepared point quota checked before copying forecasts");
    prepared[1].candidate.observed.velocity.x = 1;
    require(comparePreparedReservedTraffic(*table, prepared, *traffic, settings, recovery)
                    .traffic.status
                == PathStatus::invalidRequest,
            "different physical observations cannot be compared");
    prepared[1].candidate.observed.velocity.x = 0;
    prepared[1].candidateDestination.x += 1;
    require(comparePreparedReservedTraffic(*table, prepared, *traffic, settings, recovery)
                    .traffic.status
                == PathStatus::invalidRequest,
            "different requested destinations refused");
    prepared[1].candidateDestination = prepared[1].currentDestination;
    const auto lastStamp = prepared[1].candidateStamps.back();
    prepared[1].candidateStamps.pop_back();
    require(comparePreparedReservedTraffic(*table, prepared, *traffic, settings, recovery)
                    .traffic.status
                == PathStatus::invalidRequest,
            "missing edge provenance rejected");
    prepared[1].candidateStamps.push_back(lastStamp);
    require(table->info().agents == 1 && table->sample(1, 99, 0).position == Vec3{}
                && table->sample(1, 1, 0).status != ReservationStatus::success,
            "comparison publishes no alternative and preserves third parties");
    auto strict = settings;
    strict.gain(100000, 1);
    require(compareReservedTraffic(*table, agents, *traffic, strict, recovery).traffic.decision
                == NavigationTrafficDecision::retained,
            "group gain threshold");
    auto quota = settings;
    quota.prediction(dt, 1);
    require(compareReservedTraffic(*table, agents, *traffic, quota, recovery).traffic.status
                == PathStatus::budgetExceeded,
            "forecast quota");
    auto mismatched = recovery;
    mismatched.step(dt * 2);
    require(compareReservedTraffic(*table, agents, *traffic, settings, mismatched).traffic.status
                == PathStatus::invalidRequest,
            "fixed steps must agree");
    QueryControl control;
    control.cancellationFlag = std::make_shared<std::atomic_bool>(true);
    require(
        compareReservedTraffic(*table, agents, *traffic, settings, recovery, control).traffic.status
            == PathStatus::cancelled,
        "cancellation");
    require(comparePreparedReservedTraffic(*table, prepared, *traffic, settings, recovery, control)
                    .traffic.status
                == PathStatus::cancelled,
            "prepared comparison observes cancellation without publication");
    const std::array blocked{NavigationTimedPoint{{0, 5, 0}, 0},
                             NavigationTimedPoint{{0, 5, 0}, 200}};
    require(table->reserve(1, 100, 1, blocked).status == ReservationStatus::success,
            "block alternative");
    result = compareReservedTraffic(*table, agents, *traffic, settings, recovery);
    require(result.current.status == PathStatus::success
                && result.candidate.status == PathStatus::budgetExceeded
                && result.traffic.decision == NavigationTrafficDecision::failed,
            "exhausted departure-delay search remains a budget refusal");
    result = compareReservedTraffic(*table, agents, *traffic, settings, recovery.delay(false));
    require(result.current.status == PathStatus::success
                && result.candidate.status == PathStatus::noPath
                && result.traffic.decision == NavigationTrafficDecision::failed
                && table->info().agents == 2,
            "third-party conflict never publishes a cheaper route");
    std::cout << "group_traffic reverse=" << reverse << " isolated=1 conflict_retained=1\n";
}
void waiting() {
    const auto volume = Volume::empty({{-12, -12, -3}, {12, 12, 3}}, {.5F, 0});
    require(static_cast<bool>(volume), "crossing volume");
    auto constraint =
        std::make_shared<VolumeTrajectoryConstraint>(volume.volume->immutableSnapshot());
    std::array paths{controller(constraint, {{-6, 0, 0}, {6, 0, 0}}),
                     controller(constraint, {{0, -6, 0}, {0, 6, 0}})};
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "crossing clock");
    std::array<NavigationReservedTrafficAgent, 2> agents;
    for (std::size_t i = 0; i < agents.size(); ++i) {
        agents[i].current = agents[i].candidate = &paths[i];
        agents[i].observed.position = paths[i].path().points.front().position;
        agents[i].execution.source(table).owner(1, i + 1).body(.5F);
    }
    NavigationQueryCallbacks empty;
    empty.traversalCost([](const auto&) { return 0; });
    const auto result = compareReservedTraffic(
        *table,
        agents,
        empty,
        NavigationTrafficSettings{}.prediction(dt, 2048),
        NavigationReservationRecoverySettings{}.step(dt).steps(2048).points(10000).delay().orders(
            2));
    require(result.traffic.decision == NavigationTrafficDecision::retained
                && result.current.status == PathStatus::success,
            "equal crossing alternatives");
    double expected{}, physical{};
    for (const auto& schedule : result.current.schedules) {
        expected +=
            schedule.points[schedule.points.size() - 2].seconds - schedule.points.front().seconds;
        physical += static_cast<double>(schedule.steps) * static_cast<double>(dt);
    }
    require(expected > physical && std::abs(result.traffic.currentSeconds - expected) < 1.e-9
                && table->info().agents == 0,
            "departure waits count; extended goal holds do not");
}
void observeLayerPressure(NavigationCongestion& congestion, std::size_t count) {
    for (std::size_t layer = 0; layer < count / 2; ++layer) {
        const float z = static_cast<float>(layer) * 10;
        require(congestion.observe(layer + 1, {{-3, -3, z - 3}, {3, 3, z + 3}}, 30),
                "engine congestion increase");
    }
}
void engineScenario(bool reverse, std::size_t count = 2) {
    NavigationEngine engine;
    for (std::size_t layer = 0; layer < count / 2; ++layer) {
        const float z = static_cast<float>(layer) * 10;
        const auto volume = Volume::empty({{-12, -8, z - 3}, {12, 8, z + 3}}, {.5F, 0});
        require(static_cast<bool>(volume) && static_cast<bool>(engine.addVolume(volume.volume)),
                "engine volume");
    }
    auto table = std::make_shared<NavigationReservations>();
    require(table->advance(1, 0) == ReservationStatus::success, "engine clock");
    auto congestion = std::make_shared<NavigationCongestion>(NavigationCongestionSettings{}
                                                                 .appliesTo(CongestionScope::world)
                                                                 .blend(1)
                                                                 .hysteresis(0)
                                                                 .penalty(100));
    const TrajectoryConstraintStamp stamp{navigation_domains::volume, 91, 1};
    require(congestion->advance(stamp, 0) && engine.setCongestion(congestion), "engine traffic");
    std::vector<NavigationReservationObservation<NavigationEngineAgentHandle>> observations(count);
    std::vector<NavigationMoveRequestId> identities(count);
    const float sign = reverse ? -1.F : 1.F;
    for (std::size_t i = 0; i < observations.size(); ++i) {
        const auto agent = engine.agent([&](auto& setup) {
            setup.flight().radius(.25F).height(.5F).speed(3).reservations(
                NavigationReservationExecution{}.source(table).owner(1, i + 1).body(.5F));
        });
        require(agent.has_value(), "engine reserved agent");
        observations[i].agent = *agent;
        const auto layer = i / 2;
        const float z = static_cast<float>(layer) * 10;
        observations[i].observed.position = {-8 * sign, i % 2 ? 2.F : -2.F, z};
        require(engine.navigate(*agent,
                                observations[i].observed.position,
                                {8 * sign, observations[i].observed.position.y, z})
                        .pathStatus
                    == PathStatus::success,
                "engine initial route");
        identities[i] = engine.status(*agent).request;
    }
    const auto recovery = NavigationReservationRecoverySettings{}
                              .step(dt)
                              .steps(2048)
                              .points(count * 5000)
                              .agents(count)
                              .delay()
                              .orders(2);
    auto settings =
        NavigationTrafficSettings{}.interval(.5).cooldown(2).gain(.1, .01).prediction(dt, 2048);
    require(engine.recoverReservations(*table, observations, recovery).status
                == PathStatus::success,
            "initial admission");
    observeLayerPressure(*congestion, count);
    auto invalid = observations;
    invalid.back().agent = {};
    const auto invalidResult = engine.reconsiderReservations(*table, invalid, settings, recovery);
    require(invalidResult.traffic.decision == NavigationTrafficDecision::failed
                && invalidResult.traffic.status == PathStatus::invalidRequest,
            "a late invalid binding refuses before publishing any group attempt clock");
    const auto result = engine.reconsiderReservations(*table, observations, settings, recovery);
    std::cout << "engine group agents=" << count << " reverse=" << reverse
              << " decision=" << static_cast<int>(result.traffic.decision)
              << " status=" << static_cast<int>(result.traffic.status) << '\n';
    require(result.traffic.decision == NavigationTrafficDecision::replaced
                && result.candidate.status == PathStatus::success && table->info().agents == count,
            "engine admits the whole improved group");
    require(engine.reconsiderReservations(*table, observations, settings, recovery).traffic.decision
                == NavigationTrafficDecision::deferred,
            "group interval prevents repeated computation");
    require(congestion->collect(stamp, 0, {}), "congestion clears");
    std::size_t frame{};
    for (; frame < 2048; ++frame) {
        const double now = static_cast<double>(frame) * static_cast<double>(dt);
        require(table->advance(1, now) == ReservationStatus::success, "execution clock");
        if (frame > 0 && frame < 64 && frame % 4 == 0) {
            require(congestion->collect(stamp, now, {}), "fresh pressure snapshot");
            if (frame % 8 == 0)
                observeLayerPressure(*congestion, count);
            require(engine.reconsiderReservations(*table, observations, settings, recovery)
                            .traffic.decision
                        == NavigationTrafficDecision::deferred,
                    "alternating pressure cannot cause collective oscillation during cooldown");
        }
        if (frame == 72) {
            const auto old = table->sample(1, 1, now);
            const auto route = engine.route(observations[0].agent);
            auto tiny = settings;
            tiny.cooldown(0).prediction(dt, 1);
            const auto refused =
                engine.reconsiderReservations(*table, observations, tiny, recovery);
            require(refused.traffic.decision == NavigationTrafficDecision::failed
                        && refused.traffic.status == PathStatus::budgetExceeded
                        && table->sample(1, 1, now).position == old.position
                        && engine.route(observations[0].agent)->path.length == route->path.length,
                    "failed group replacement preserves live routes and schedules");
            require(engine.reconsiderReservations(*table, observations, settings, recovery)
                            .traffic.decision
                        == NavigationTrafficDecision::deferred,
                    "failed candidate keeps its attempt clock and cannot implicitly retry");
        }
        std::vector<Vec3> before, after;
        for (const auto& observation : observations)
            before.push_back(observation.observed.position);
        bool complete = true;
        for (std::size_t i = 0; i < observations.size(); ++i) {
            auto& observation = observations[i];
            require(engine.status(observation.agent).request == identities[i],
                    "request identity retained");
            if (engine.status(observation.agent).state == NavigationEngineAgentState::succeeded)
                continue;
            complete = false;
            const auto command = engine.update(observation.agent, observation.observed, dt);
            require(command.movement.valid, "joint reserved physical command");
            observation.observed.position += command.movement.desiredVelocity * dt;
            observation.observed.velocity = command.movement.desiredVelocity;
            observation.observed.acceleration = command.movement.desiredAcceleration;
            observation.observed.forward = command.movement.desiredForward;
            observation.observed.up = command.movement.desiredUp;
        }
        for (const auto& observation : observations)
            after.push_back(observation.observed.position);
        require(motion_test::separatedSweeps(before, after, 1),
                "executed body sweeps remain separated");
        if (complete)
            break;
    }
    require(frame < 2048, "all agents physically arrive after group reconsideration");
    std::cout << "reserved_traffic_arrivals=" << count << " reverse=" << reverse
              << " steps=" << frame << '\n';
}
} // namespace
int main() {
    try {
        const std::array before{Vec3{-2, 0, 0}, Vec3{2, 0, 0}};
        const std::array after{Vec3{2, 0, 0}, Vec3{-2, 0, 0}};
        require(!motion_test::separatedSweeps(before, after, 1),
                "independent oracle detects crossing between separated frame endpoints");
        provenance();
        scenario(false);
        scenario(true);
        waiting();
        engineScenario(false);
        engineScenario(true);
        engineScenario(false, 64);
        engineScenario(true, 64);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
