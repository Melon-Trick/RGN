#pragma once

#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/planning/coordination/navigation_congestion.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>

#include <array>
#include <chrono>
#include <cmath>
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace coordination_test {
using CongestionEvidence = std::function<void(
    const beyond_the_stars::PathResult&, const beyond_the_stars::PathResult&, double)>;
inline void verifyReservationExecution(beyond_the_stars::NavigationEngine& engine,
                                       beyond_the_stars::NavigationEngineAgentHandle agent,
                                       beyond_the_stars::Vec3 start,
                                       beyond_the_stars::Vec3 goal,
                                       const beyond_the_stars::NavigationRequestSettings& query) {
    using namespace beyond_the_stars;
    const auto plan = engine.motionPlan(agent);
    if (!plan || plan->segmentCount() != 1 || plan->departure(0)) {
        std::cout << "reservation_gate=unsupported_route\n";
        return;
    }
    MovementState state;
    state.position = start;
    constexpr float dt = .03125F;
    const auto reference = engine.update(agent, state, dt);
    if (!reference.movement.valid) {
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
    std::cout << "reservation_gate=accepted\n";
}
// The same retained-policy contract is replayed on synthetic and external, edited worlds.
inline bool verifyCongestion(const beyond_the_stars::INavigationProvider& provider,
                             beyond_the_stars::Vec3 start,
                             beyond_the_stars::Vec3 goal,
                             const CongestionEvidence& evidence = {}) {
    using namespace beyond_the_stars;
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
    verifyReservationExecution(engine, *agent, start, goal, query);
    return true;
}
} // namespace coordination_test
