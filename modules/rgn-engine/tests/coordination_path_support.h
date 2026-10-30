#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/planning/coordination/navigation_congestion.h>
#include <rgn/planning/core/i_navigation_provider.h>

#include <array>
#include <chrono>
#include <cmath>
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace coordination_test {
using CongestionEvidence =
    std::function<void(const rgn::PathResult&, const rgn::PathResult&, double)>;
inline void verifyReservationExecution(rgn::NavigationEngine& engine,
                                       rgn::NavigationEngineAgentHandle agent,
                                       rgn::Vec3 start,
                                       rgn::Vec3 goal,
                                       const rgn::NavigationRequestSettings& query,
                                       bool requireArrival = false) {
    using namespace rgn;
    const auto plan = engine.motionPlan(agent);
    if (!plan || plan->segmentCount() != 1 || plan->departure(0)) {
        if (requireArrival)
            throw std::runtime_error("required physical regression has no continuous route");
        std::cout << "reservation_gate=unsupported_route\n";
        return;
    }
    MovementState state;
    state.position = start;
    constexpr float dt = .03125F;
    const auto reference = engine.update(agent, state, dt);
    if (!reference.movement.valid) {
        if (requireArrival)
            throw std::runtime_error("required physical regression refuses its first step");
        std::cout << "reservation_gate=baseline_motion_refused\n";
        return;
    }
    auto table = std::make_shared<NavigationReservations>();
    const std::array step{NavigationTimedPoint{start, 0},
                          NavigationTimedPoint{start + reference.movement.desiredVelocity * dt,
                                               static_cast<double>(dt)}};
    if (table->advance(1, 0) != ReservationStatus::success
        || table->reserve(1, 1, .01F, step).status != ReservationStatus::success
        || !engine.setReservationExecution(
            agent, NavigationReservationExecution{}.source(table).owner(1, 1).body(0)))
        throw std::runtime_error("corpus execution reservation binding");
    if (engine.navigate(agent, start, goal, query).status != NavigationEngineStatus::success)
        throw std::runtime_error("corpus execution replay planning");
    const auto actual = engine.update(agent, state, dt);
    if (!actual.movement.valid
        || actual.movement.desiredVelocity != reference.movement.desiredVelocity
        || actual.movement.desiredAcceleration != reference.movement.desiredAcceleration
        || engine.reservationExecutionStatus(agent)->status != ReservationStatus::success)
        throw std::runtime_error("reservation gate changes external controller motion");
    state.position += actual.movement.desiredVelocity * dt;
    state.velocity = actual.movement.desiredVelocity;
    state.acceleration = actual.movement.desiredAcceleration;
    state.forward = actual.movement.desiredForward;
    state.up = actual.movement.desiredUp;
    if (table->advance(1, static_cast<double>(dt)) != ReservationStatus::success)
        throw std::runtime_error("corpus replan clock");
    const std::array observations{NavigationReservationObservation{agent, state}};
    const auto baselinePreview = engine.reservationTrajectory(
        agent, state, NavigationMotionScheduleSettings{}.step(dt).steps(16384));
    const auto oldAllocation = table->sample(1, 1, static_cast<double>(dt));
    const auto replan = engine.replanReservations(
        *table,
        observations,
        NavigationReservationRecoverySettings{}.step(dt).steps(16384).points(32768));
    if (replan.status != PathStatus::success) {
        // A successful geometric query and first step do not certify the full physical route.
        // Retain this negative contract; only an already infeasible controller may be refused.
        // Do not report it as a physical arrival or delete the reachable geometric query.
        if (baselinePreview.status == PathStatus::noPath && replan.status == PathStatus::noPath
            && table->sample(1, 1, static_cast<double>(dt)).position == oldAllocation.position) {
            if (requireArrival)
                throw std::runtime_error("required physical regression refuses its full motion");
            std::cout << "reserved_replan=physical_refusal baseline_steps=" << baselinePreview.steps
                      << " start=" << start.x << ',' << start.y << ',' << start.z
                      << " goal=" << goal.x << ',' << goal.y << ',' << goal.z << '\n';
            return;
        }
        // A budget-exhausted baseline proves neither feasibility nor infeasibility.
        // Preserve the refusal/assertion, but retain both outcomes to distinguish a
        // lost successful forecast from two inconclusive bounded forecasts.
        throw std::runtime_error(
            "external reserved replan refused: baseline_status="
            + std::to_string(static_cast<int>(baselinePreview.status))
            + " baseline_steps=" + std::to_string(baselinePreview.steps)
            + " replan_status=" + std::to_string(static_cast<int>(replan.status)));
    }
    if (requireArrival) {
        const std::array goals{goal};
        const auto previous = engine.status(agent).request;
        if (engine.navigateReservations(
                      *table,
                      observations,
                      goals,
                      NavigationReservationRecoverySettings{}.step(dt).steps(16384).points(32768))
                    .status
                != PathStatus::success
            || engine.status(agent).request == previous)
            throw std::runtime_error("external group destination admission failed");
        std::cout << "reserved_group_goals=admitted\n";
        // Corpus query endpoints may be above the reconstructed surface. A formation slot is
        // an exact physical destination, so use the endpoint returned by domain projection.
        const auto route = engine.route(agent);
        if (!route || route->path.points.empty())
            throw std::runtime_error("external formation has no projected destination");
        const auto target = route->path.points.back().position;
        std::cout << "formation_projection_distance=" << distance(goal, target) << '\n';
        const std::array slots{NavigationFormationSlot{77, target, .1F}};
        const auto formation = engine.navigateFormation(
            *table,
            observations,
            {},
            NavigationFormationSettings{}.layout(NavigationFormationShape::custom),
            NavigationReservationRecoverySettings{}.step(dt).steps(16384).points(32768),
            slots);
        if (formation.placement.status != PathStatus::success
            || formation.admission.status != PathStatus::success
            || formation.placement.assignments.front().slot != 77)
            throw std::runtime_error("external fine formation admission failed");
        std::cout << "reserved_fine_formation=admitted cost=" << formation.placement.totalCost
                  << '\n';
    }
    std::size_t frames = 1;
    for (; frames < 16384; ++frames) {
        if (engine.status(agent).state == NavigationEngineAgentState::succeeded)
            break;
        if (table->advance(1, static_cast<double>(frames) * static_cast<double>(dt))
            != ReservationStatus::success)
            throw std::runtime_error("corpus physical replan clock");
        const auto command = engine.update(agent, state, dt);
        if (!command.movement.valid)
            throw std::runtime_error("external replanned schedule lost executable motion at "
                                     + std::to_string(frames) + ": " + command.message + " status="
                                     + std::to_string(static_cast<int>(command.pathStatus)));
        state.position += command.movement.desiredVelocity * dt;
        state.velocity = command.movement.desiredVelocity;
        state.acceleration = command.movement.desiredAcceleration;
        state.forward = command.movement.desiredForward;
        state.up = command.movement.desiredUp;
        if (command.state == NavigationEngineAgentState::succeeded)
            break;
    }
    if (frames == 16384)
        throw std::runtime_error("external replanned schedule never arrives");
    std::cout << "reservation_gate=accepted reserved_replan_steps=" << frames << '\n';
}
// The same retained-policy contract is replayed on synthetic and external, edited worlds.
inline bool verifyCongestion(const rgn::INavigationProvider& provider,
                             rgn::Vec3 start,
                             rgn::Vec3 goal,
                             const CongestionEvidence& evidence = {},
                             bool requireProjectedArrival = false) {
    using namespace rgn;
    TrajectoryConstraintStamp stamp;
    auto identity = std::make_shared<NavigationQueryCallbacks>();
    identity->traversalCost([&](const QueryPolicyContext& c) {
        stamp = {c.domain, c.source, c.revision};
        return c.defaultValue;
    });
    QueryOptions options;
    options.search.allowPartial = false;
    // Select samples without a custom cost. A changed search must not silently replace a
    // previously reachable sample when even its identity-policy query starts exhausting budget.
    if (!provider.findPath(start, goal, options))
        return false;
    options.customPolicy(identity);
    const auto reference = provider.findPath(start, goal, options);
    if (!reference)
        throw std::runtime_error("identity policy lost a reachable congestion sample");
    NavigationCongestion congestion(
        NavigationCongestionSettings{}.appliesTo(CongestionScope::world));
    if (!congestion.advance(stamp, 0) || !congestion.observe(1, provider.bounds(), 2))
        throw std::runtime_error("congestion provider setup");
    // Independent uniform-density host oracle. Both implementations must arrive under the
    // existing search budget, including edited worlds and both route directions.
    auto oracle = std::make_shared<NavigationQueryCallbacks>();
    oracle->traversalCost(
        [](const QueryPolicyContext& c) { return c.defaultValue + 2 * distance(c.from, c.to); });
    options.customPolicy(oracle);
    const auto expected = provider.findPath(start, goal, options);
    options.customPolicy(congestion.capture());
    const auto begun = std::chrono::steady_clock::now();
    const auto rerouted = provider.findPath(start, goal, options);
    const auto elapsed =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begun).count();
    if (evidence)
        evidence(reference, rerouted, elapsed);
    if (rerouted.status != PathStatus::success || rerouted.status != expected.status
        || (rerouted
            && (rerouted.path.cost <= reference.path.cost
                || std::abs(rerouted.path.cost - expected.path.cost)
                       > 1.0e-5F * expected.path.cost)))
        throw std::runtime_error("global congestion must influence domain search costs: baseline="
                                 + std::to_string(reference.path.cost)
                                 + " actual=" + std::to_string(rerouted.path.cost)
                                 + " status=" + std::to_string(static_cast<int>(rerouted.status))
                                 + " " + rerouted.message);
    // Exercise the product consumer against the independent host policy, on the same
    // external/edited provider and both directions. Motion admission remains identical.
    NavigationEngine engine;
    const auto borrowed = std::shared_ptr<const INavigationProvider>(&provider, [](const auto*) {});
    if (!engine.registerProvider(borrowed))
        throw std::runtime_error("congestion engine provider admission");
    NavigationAgentSettings body;
    body.domains = {provider.domain()};
    body.body.radius = 0;
    const auto agent = engine.createAgent(body);
    if (!agent)
        throw std::runtime_error("congestion engine agent admission");
    NavigationRequestSettings query;
    query.pathfinding.search.allowPartial = false;
    query.pathfinding.customPolicy(oracle);
    const auto expectedStart = engine.navigate(*agent, start, goal, query);
    const auto expectedRoute = engine.route(*agent);
    auto attached = std::make_shared<NavigationCongestion>(
        NavigationCongestionSettings{}.appliesTo(CongestionScope::world));
    const NavigationCongestionObservation collected{1, provider.bounds(), 2, 0};
    if (!attached->collect(stamp, 0, {&collected, 1}) || !engine.setCongestion(attached))
        throw std::runtime_error("congestion engine attachment");
    query.pathfinding.customPolicy(nullptr);
    const auto actualStart = engine.navigate(*agent, start, goal, query);
    const auto actualRoute = engine.route(*agent);
    if (actualStart.status != expectedStart.status
        || actualStart.pathStatus != expectedStart.pathStatus
        || actualRoute.has_value() != expectedRoute.has_value())
        throw std::runtime_error("congestion engine differs from independent host policy status");
    if (actualRoute
        && (actualRoute->path.cost != expectedRoute->path.cost
            || actualRoute->path.points.size() != expectedRoute->path.points.size()))
        throw std::runtime_error("congestion engine differs from independent host policy route");
    if (actualRoute)
        for (std::size_t i = 0; i < actualRoute->path.points.size(); ++i)
            if (actualRoute->path.points[i].position != expectedRoute->path.points[i].position)
                throw std::runtime_error("congestion engine changes host policy geometry");
    if (!congestion.advance(stamp, 20))
        throw std::runtime_error("expire provider observations");
    options.customPolicy(congestion.capture());
    const auto expired = provider.findPath(start, goal, options);
    if (!expired || expired.path.cost != reference.path.cost)
        throw std::runtime_error("expired observations restore baseline routing cost");
    if (requireProjectedArrival && (!actualRoute || actualRoute->path.points.empty()))
        throw std::runtime_error("required physical regression has no projected start");
    verifyReservationExecution(engine,
                               *agent,
                               requireProjectedArrival ? actualRoute->path.points.front().position
                                                       : start,
                               goal,
                               query,
                               requireProjectedArrival);
    return true;
}
} // namespace coordination_test
