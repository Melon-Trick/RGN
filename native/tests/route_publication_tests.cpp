#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <memory>
#include <thread>
#include <utility>

namespace {
using namespace beyond_the_stars;

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

NavigationEngineFrame awaitRoute(NavigationEngine& engine,
                                 NavigationEngineAgentHandle agent,
                                 const MovementState& state) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    auto frame = engine.update(agent, state, 0.05F);
    while (frame.state == NavigationEngineAgentState::awaitingPath
           && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::yield();
        frame = engine.update(agent, state, 0.05F);
    }
    return frame;
}

class PublishedProvider final : public INavigationProvider {
public:
    explicit PublishedProvider(Aabb area = {{0, -2, -2}, {10, 2, 2}}, bool support = false)
        : area_(area), support_(support) {}
    NavDomain domain() const noexcept override {
        return navigation_domains::ground;
    }
    bool valid() const noexcept override {
        return true;
    }
    Aabb bounds() const noexcept override {
        return area_;
    }
    std::uint64_t revision() const noexcept override {
        return published.load();
    }
    PathResult findPath(Vec3 start, Vec3 goal, const QueryOptions&) const override {
        if (!area_.contains(start) || !area_.contains(goal))
            return {PathStatus::noPath, {}, "outside fixture"};
        Path path;
        path.points = {{start}, {goal}};
        path.length = distance(start, goal);
        path.cost = path.length;
        if (support_) {
            static std::atomic_uint64_t nextSource{1};
            auto geometry = std::make_shared<NavigationCorridorSnapshot>();
            geometry->domain = navigation_domains::ground;
            geometry->source = nextSource++;
            geometry->bakedAgentRadius = 1;
            geometry->bakedAgentHeight = 3;
            geometry->vertices = {{area_.min.x, area_.min.y, 0},
                                  {area_.max.x, area_.min.y, 0},
                                  {area_.max.x, area_.max.y, 0},
                                  {area_.min.x, area_.max.y, 0}};
            geometry->triangles = {{0, 1, 2}, {0, 2, 3}};
            geometry->cells = {{1, 0, 4, 4, 0, 2, false}};
            path.topology = {{0, 1, std::move(geometry)}};
        }
        if (publishDuringQuery.exchange(false))
            ++published;
        if (invokeQueryHook.exchange(false))
            queryHook();
        return {PathStatus::success, std::move(path), {}};
    }
    mutable std::atomic_uint64_t published;
    mutable std::atomic_bool publishDuringQuery;
    mutable std::atomic_bool invokeQueryHook;
    std::function<void()> queryHook;

private:
    Aabb area_;
    bool support_{};
};

bool planningAndReplacement() {
    auto provider = std::make_shared<PublishedProvider>();
    MultiDomainPlanner planner;
    const auto id = planner.registerProvider(provider);
    const auto route = planner.findPath({1, 0, 0}, {9, 0, 0});
    bool ok = require(id && route && route.segments.size() == 1
                          && route.segments.front().providerSnapshot.lock() == provider
                          && route.segments.front().providerRevision == 0,
                      "route must retain the identity/revision consulted by planning");
    provider->publishDuringQuery = true;
    const auto stale = planner.findPath({1, 0, 0}, {9, 0, 0});
    ok &= require(stale.query.status == PathStatus::staleVolume && stale.segments.empty(),
                  "a route crossing publication must not be stamped with the final revision");

    NavigationService service;
    const auto registered = service.registerProvider(provider);
    const auto agent = service.registerAgent({});
    if (!registered || !agent || !service.navigate(*agent, {1, 0, 0}, {9, 0, 0}))
        return false;
    ++provider->published;
    MovementState state;
    state.position = {1, 0, 0};
    auto output = service.update(*agent, state, 0.05F);
    ok &= require(output.state == NavigationServiceState::failed
                      && output.pathStatus == PathStatus::staleVolume && !output.movement.valid,
                  "a changed provider must not emit walking commands from the old plan");
    if (!service.navigate(*agent, state.position, {9, 0, 0}))
        return false;
    auto replacement = std::make_shared<PublishedProvider>();
    replacement->published = provider->published.load();
    if (!service.replaceProvider(*registered, replacement))
        return false;
    output = service.update(*agent, state, 0.05F);
    ok &= require(output.pathStatus == PathStatus::staleVolume,
                  "equal revision numbers must not alias two different provider objects");
    return ok;
}

bool engineRecoveryAndCancellation() {
    NavigationEngine engine;
    auto provider = std::make_shared<PublishedProvider>();
    const auto region = engine.registerProvider(provider);
    const auto agent = engine.createAgent();
    if (!region || !agent || !engine.navigate(*agent, {1, 0, 0}, {9, 0, 0}))
        return false;
    MovementState state;
    state.position = {1, 0, 0};
    ++provider->published;
    auto frame = engine.update(*agent, state, 0.05F);
    bool ok =
        require(frame.state == NavigationEngineAgentState::awaitingPath && !frame.movement.valid
                    && engine.status(*agent).state == NavigationEngineAgentState::awaitingPath,
                "Engine must expose a recoverable stale route without moving on it");
    frame = awaitRoute(engine, *agent, state);
    ok &= require(frame.state == NavigationEngineAgentState::moving && frame.movement.valid
                      && engine.runtimeStats().automaticRepaths == 1,
                  "the native Engine must recalculate from the next observed position");
    ++provider->published;
    static_cast<void>(engine.update(*agent, state, 0.05F));
    if (!engine.cancel(*agent))
        return false;
    frame = engine.update(*agent, state, 0.05F);
    ok &= require(frame.state == NavigationEngineAgentState::cancelled
                      && engine.runtimeStats().automaticRepaths == 1,
                  "cancellation must discard pending automatic recovery");
    return ok;
}

bool provenanceDoesNotPinProvider() {
    MultiDomainPlanner planner;
    auto provider = std::make_shared<PublishedProvider>();
    const auto id = planner.registerProvider(provider);
    const auto route = planner.findPath({1, 0, 0}, {9, 0, 0});
    if (!id || !route || route.segments.empty() || !planner.unregisterProvider(*id))
        return false;
    provider.reset();
    return require(route.segments.front().providerSnapshot.expired()
                       && route.query.path.points.size() == 2,
                   "retained route evidence must not pin the removed provider dataset");
}

bool transitionPublication() {
    bool ok = true;
    for (int mutation = 0; mutation < 4; ++mutation) {
        NavigationService service;
        const auto from = service.registerProvider(
            std::make_shared<PublishedProvider>(Aabb{{0, -2, -2}, {4, 2, 2}}));
        const auto to = service.registerProvider(
            std::make_shared<PublishedProvider>(Aabb{{6, -2, -2}, {10, 2, 2}}));
        const auto agent = service.registerAgent({});
        if (!from || !to || !agent)
            return false;
        NavDomainTransition link;
        link.fromProvider = *from;
        link.toProvider = *to;
        link.entry = {3, 0, 0};
        link.exit = {7, 0, 0};
        const auto id = service.addTransition(link);
        if (!id || !service.navigate(*agent, {1, 0, 0}, {9, 0, 0}))
            return false;
        link.id = *id;
        if (mutation == 0) {
            if (!service.removeTransition(*id))
                return false;
        } else if (mutation == 1) {
            link.enabled = false;
            if (!service.updateTransition(link))
                return false;
        } else if (mutation == 2) {
            link.entry = {3.5F, 0, 0};
            if (!service.updateTransition(link))
                return false;
        } else {
            link.traversalCost = 10;
            if (!service.addTransition(link))
                return false;
        }
        MovementState state;
        state.position = {1, 0, 0};
        const auto output = service.update(*agent, state, 0.05F);
        ok &=
            mutation == 3
                ? require(output.state == NavigationServiceState::followingPath
                              && output.movement.valid,
                          "an unrelated graph publication must preserve a current route")
                : require(output.pathStatus == PathStatus::staleVolume
                              && output.state == NavigationServiceState::failed
                              && !output.movement.valid,
                          "removed, disabled or edited transitions must invalidate pending routes");
    }
    return ok;
}

bool transitionTransactionProvenance() {
    MultiDomainPlanner planner;
    planner.disableAutomaticTransitions();
    const auto from =
        planner.registerProvider(std::make_shared<PublishedProvider>(Aabb{{0, -2, -2}, {4, 2, 2}}));
    const auto to = planner.registerProvider(
        std::make_shared<PublishedProvider>(Aabb{{6, -2, -2}, {10, 2, 2}}));
    if (!from || !to)
        return false;
    NavDomainTransition link;
    link.fromProvider = *from;
    link.toProvider = *to;
    link.entry = {3, 0, 0};
    link.exit = {7, 0, 0};
    link.bidirectional = true;
    const auto id = planner.addTransition(link);
    const auto forward = planner.findPath({1, 0, 0}, {9, 0, 0});
    const auto reverse = planner.findPath({9, 0, 0}, {1, 0, 0});
    if (!id || !forward || !reverse || forward.transitions.size() != 1
        || reverse.transitions.size() != 1)
        return false;
    link.id = *id;
    const auto& traversal = forward.transitions.front();
    bool ok = require(traversal.transitionRevision != 0 && planner.transitionCurrent(traversal)
                          && planner.transitionCurrent(reverse.transitions.front()),
                      "both orientations must carry the same published registration provenance");
    {
        auto transaction = planner.beginGraphTransaction();
        link.enabled = false;
        if (!planner.updateTransition(link))
            return false;
        ok &= require(planner.transitionCurrent(traversal),
                      "an unpublished transaction must not invalidate an executable route");
    }
    ok &= require(planner.transitionCurrent(traversal),
                  "rollback must restore registration data and revision together");
    {
        auto transaction = planner.beginGraphTransaction();
        if (!planner.updateTransition(link))
            return false;
        transaction.commit();
    }
    ok &= require(!planner.transitionCurrent(traversal)
                      && !planner.transitionCurrent(reverse.transitions.front()),
                  "committed disable must invalidate both orientations");
    link.enabled = true;
    if (!planner.updateTransition(link))
        return false;
    const auto refreshed = planner.findPath({1, 0, 0}, {9, 0, 0});
    ok &= require(refreshed && refreshed.transitions.size() == 1
                      && planner.transitionCurrent(refreshed.transitions.front())
                      && !planner.transitionCurrent(traversal),
                  "disable/enable must not resurrect an obsolete revision");
    return ok;
}

bool transitionChangedDuringPreparation() {
    NavigationService service;
    auto source = std::make_shared<PublishedProvider>(Aabb{{0, -2, -2}, {4, 2, 2}});
    const auto from = service.registerProvider(source);
    const auto to = service.registerProvider(
        std::make_shared<PublishedProvider>(Aabb{{6, -2, -2}, {10, 2, 2}}));
    const auto agent = service.registerAgent({});
    if (!from || !to || !agent)
        return false;
    NavDomainTransition link;
    link.fromProvider = *from;
    link.toProvider = *to;
    link.entry = {3, 0, 0};
    link.exit = {7, 0, 0};
    const auto id = service.addTransition(link);
    if (!id)
        return false;
    bool removed = false;
    source->queryHook = [&] { removed = service.removeTransition(*id); };
    source->invokeQueryHook = true;
    if (!service.navigate(*agent, {1, 0, 0}, {9, 0, 0}))
        return false;
    const auto output = service.status(*agent);
    return require(removed && output.state == NavigationServiceState::failed
                       && output.pathStatus == PathStatus::staleVolume,
                   "motion preparation must not publish a link from an obsolete graph snapshot");
}

bool engagedTransitionSurvivesRemoval(bool removeFuture) {
    NavigationService service;
    const auto from = service.registerProvider(
        std::make_shared<PublishedProvider>(Aabb{{0, -2, -2}, {4, 2, 2}}, true));
    const auto to = service.registerProvider(
        std::make_shared<PublishedProvider>(Aabb{{6, -2, -2}, {10, 2, 2}}, true));
    const auto final = service.registerProvider(
        std::make_shared<PublishedProvider>(Aabb{{12, -2, -2}, {16, 2, 2}}, true));
    constexpr auto jump = NavAction::fromName("test.removed-jump");
    NavigationAgentProfile profile;
    static_cast<void>(profile.actions.allow(jump));
    const auto agent = service.registerAgent(profile);
    if (!from || !to || !final || !agent)
        return false;
    NavDomainTransition link;
    link.fromProvider = *from;
    link.toProvider = *to;
    link.entry = {3, 0, 0};
    link.exit = {7, 0, 0};
    link.action = jump;
    const auto id = service.addTransition(link);
    link.fromProvider = *to;
    link.toProvider = *final;
    link.entry = {9, 0, 0};
    link.exit = {13, 0, 0};
    const auto future = service.addTransition(link);
    if (!id || !future
        || !service.registerActionHandler(jump, NavigationActionRegistration::external())
        || !service.navigate(*agent, {1, 0, 0}, {15, 0, 0}))
        return false;
    MovementState state;
    state.position = {1, 0, 0};
    for (int step = 0; step < 30; ++step) {
        const auto output = service.update(*agent, state, 0.05F);
        const auto pending = service.pendingAction(*agent);
        if (!pending) {
            if (output.movement.valid)
                state.position = output.movement.target;
            continue;
        }
        if (!service.removeTransition(removeFuture ? *future : *id))
            return false;
        static_cast<void>(service.update(*agent, state, 0.05F));
        const auto retained = service.pendingAction(*agent);
        if (!require(retained && retained->execution.id == pending->execution.id,
                     "removing a registered link must not restart an engaged physical action"))
            return false;
        if (!service.completeAction(*agent,
                                    pending->execution.id,
                                    pending->execution.request,
                                    NavigationActionStatus::succeeded))
            return false;
        state.position = pending->landing;
        const auto landed = service.update(*agent, state, 0.05F);
        if (removeFuture)
            return require(landed.state == NavigationServiceState::failed
                               && landed.pathStatus == PathStatus::staleVolume
                               && !landed.movement.valid && !service.pendingAction(*agent),
                           "a removed future link must prevent walking after the current landing");
        return require(landed.state == NavigationServiceState::followingPath
                           && !service.pendingAction(*agent),
                       "a completed removed link must not invalidate the destination segment");
    }
    return require(false, "fixture never engaged the link");
}

bool actionSurvivesPublication(bool destinationChanges,
                               bool explicitInvalidation,
                               bool wrongLanding = false) {
    NavigationEngine engine;
    auto first = std::make_shared<PublishedProvider>(Aabb{{0, -2, -2}, {4, 2, 2}}, true);
    auto second = std::make_shared<PublishedProvider>(Aabb{{6, -2, -2}, {10, 2, 2}}, true);
    const auto from = engine.registerProvider(first);
    const auto to = engine.registerProvider(second);
    constexpr auto jump = NavAction::fromName("test.publication-jump");
    NavigationAgentSettings settings;
    static_cast<void>(settings.actions.allow(jump));
    const auto agent = engine.createAgent(settings);
    if (!from || !to || !agent)
        return false;
    NavigationConnection connection;
    connection.from = from.region;
    connection.to = to.region;
    connection.entry = {3, 0, 0};
    connection.exit = {7, 0, 0};
    connection.action = jump;
    if (!engine.connectRegions(connection)
        || !engine.registerTraversalAction(jump, NavigationActionRegistration::external())
        || !engine.navigate(*agent, {1, 0, 0}, {9, 0, 0}))
        return false;
    MovementState state;
    state.position = {1, 0, 0};
    for (int index = 0; index < 30; ++index) {
        const auto frame = engine.update(*agent, state, 0.05F);
        const auto pending = engine.pendingAction(*agent);
        if (!pending) {
            if (frame.movement.valid)
                state.position = frame.movement.target;
            continue;
        }
        ++(destinationChanges ? second : first)->published;
        if (explicitInvalidation)
            engine.notifyNavigationChanged(second->bounds());
        static_cast<void>(engine.update(*agent, state, 0.05F));
        const auto stillPending = engine.pendingAction(*agent);
        if (!require(stillPending && stillPending->execution.id == pending->execution.id
                         && stillPending->execution.request == pending->execution.request,
                     "publication must not cancel or restart a physical action already handed off"))
            return false;
        if (!engine.completeAction(*agent,
                                   pending->execution.id,
                                   pending->execution.request,
                                   NavigationActionStatus::succeeded))
            return false;
        state.position = pending->landing;
        if (wrongLanding)
            state.position.z += 1;
        const auto landed = engine.update(*agent, state, 0.05F);
        if (wrongLanding)
            return require(landed.state == NavigationEngineAgentState::failed
                               && landed.pathStatus == PathStatus::noPath && !landed.movement.valid,
                           "publication must not bypass the original landing support certificate");
        if (destinationChanges) {
            if (!require(landed.state == NavigationEngineAgentState::awaitingPath
                             && !landed.movement.valid,
                         "changed landing data must be replanned before walking resumes"))
                return false;
            const auto recovered = awaitRoute(engine, *agent, state);
            return require(recovered.state == NavigationEngineAgentState::moving
                               && recovered.movement.valid && !engine.pendingAction(*agent),
                           "recovery must start at the observed landing, not replay the jump");
        }
        return require(
            landed.state == NavigationEngineAgentState::moving
                && engine.runtimeStats().automaticRepaths == 0,
            "changes to completed provider ranges must not invalidate the remaining plan");
    }
    return require(false, "fixture never reached the physical action");
}
} // namespace

int main() {
    bool ok = planningAndReplacement();
    ok &= provenanceDoesNotPinProvider();
    ok &= transitionPublication();
    ok &= transitionTransactionProvenance();
    ok &= transitionChangedDuringPreparation();
    ok &= engagedTransitionSurvivesRemoval(false);
    ok &= engagedTransitionSurvivesRemoval(true);
    ok &= engineRecoveryAndCancellation();
    ok &= actionSurvivesPublication(true, false);
    ok &= actionSurvivesPublication(true, true);
    ok &= actionSurvivesPublication(false, false);
    ok &= actionSurvivesPublication(true, false, true);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
