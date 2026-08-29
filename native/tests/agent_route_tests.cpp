#include <beyond_the_stars/navigation/navigation.h>

#include <atomic>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <type_traits>
#include <utility>

namespace {

bool require(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}

class BoxProvider final : public beyond_the_stars::INavigationProvider {
public:
    BoxProvider(
        beyond_the_stars::NavDomain domain,
        beyond_the_stars::Aabb bounds,
        std::shared_ptr<std::atomic<float>> observedRadius)
        : domain_(domain), bounds_(bounds),
          observedRadius_(std::move(observedRadius)) {}

    [[nodiscard]] beyond_the_stars::NavDomain domain() const noexcept override {
        return domain_;
    }
    [[nodiscard]] bool valid() const noexcept override {
        return bounds_.valid();
    }
    [[nodiscard]] beyond_the_stars::Aabb bounds() const noexcept override {
        return bounds_;
    }
    [[nodiscard]] beyond_the_stars::PathResult findPath(
        beyond_the_stars::Vec3 start, beyond_the_stars::Vec3 goal,
        const beyond_the_stars::QueryOptions& options) const override {
        using namespace beyond_the_stars;
        observedRadius_->store(
            options.traversal.agentRadius, std::memory_order_relaxed);
        if (!bounds_.contains(start, 0.001F) ||
            !bounds_.contains(goal, 0.001F))
            return {PathStatus::noPath, {}, "outside provider"};
        Path path;
        path.points = {{start, 0, {}}, {goal, 0, {}}};
        path.cost = distance(start, goal);
        return {PathStatus::success, std::move(path), {}};
    }

private:
    beyond_the_stars::NavDomain domain_;
    beyond_the_stars::Aabb bounds_;
    std::shared_ptr<std::atomic<float>> observedRadius_;
};

} // namespace

int main() {
    using namespace beyond_the_stars;
    static_assert(!std::is_constructible_v<
                  AgentRoutePlanner, MultiDomainPlanner&&>);
    bool ok = true;
    MultiDomainPlanner topology;
    AgentRoutePlanner routes(topology);
    const auto observedRadius = std::make_shared<std::atomic<float>>(0.0F);
    constexpr NavDomain zeroGravity =
        NavDomain::fromName("test.zero-gravity");

    ok &= require(zeroGravity.valid() &&
                      zeroGravity == NavDomain::fromName("test.zero-gravity") &&
                      zeroGravity != navigation_domains::volume &&
                      !NavigationDomainSet::all().allows({}),
                  "agent routing must use stable generic domain identifiers");
    ok &= require(
        !topology.registerProvider(std::make_shared<BoxProvider>(
            NavDomain{}, Aabb{{-1.0F, -1.0F, -1.0F},
                              {1.0F, 1.0F, 1.0F}},
            observedRadius)),
        "topology providers must publish a valid navigation domain");
    const auto ground = topology.registerProvider(
        std::make_shared<BoxProvider>(
            navigation_domains::ground,
            Aabb{{-4.0F, -2.0F, -2.0F}, {0.0F, 2.0F, 2.0F}},
            observedRadius));
    const auto volume = topology.registerProvider(
        std::make_shared<BoxProvider>(
            zeroGravity,
            Aabb{{0.0F, -2.0F, -2.0F}, {4.0F, 2.0F, 2.0F}},
            observedRadius));
    if (!ground || !volume) return EXIT_FAILURE;

    NavDomainTransition invalid;
    invalid.fromProvider = *ground;
    invalid.toProvider = *volume;
    invalid.entry = {-5.0F, 0.0F, 0.0F};
    invalid.exit = {0.25F, 0.0F, 0.0F};
    ok &= require(!topology.addTransition(invalid),
                  "topology must reject transition endpoints outside providers");

    constexpr NavAction changeGravity =
        NavAction::fromName("test.change-gravity");
    NavDomainTransition gravity;
    gravity.fromProvider = *ground;
    gravity.toProvider = *volume;
    gravity.entry = {-0.25F, 0.0F, 0.0F};
    gravity.exit = {0.25F, 0.0F, 0.0F};
    gravity.action = changeGravity;
    const auto gravityId = topology.addTransition(gravity);
    ok &= require(gravityId.has_value(),
                  "valid action-gated transitions must enter the topology");

    AgentRouteQuery query;
    query.start = {-3.0F, 0.0F, 0.0F};
    query.goal = {3.0F, 0.0F, 0.0F};
    query.agent.radius = 0.75F;
    query.pathfinding.traversal.agentRadius = 0.25F;
    ok &= require(routes.findPath(query).query.status == PathStatus::noPath,
                  "a walking agent must not enter an unavailable domain");

    static_cast<void>(query.agent.domains.allow(zeroGravity));
    ok &= require(routes.findPath(query).query.status == PathStatus::noPath,
                  "domain access must not bypass transition action capability");
    static_cast<void>(query.agent.actions.allow(changeGravity));
    const auto routed = routes.findPath(query);
    ok &= require(routed && routed.segments.size() == 2 &&
                      routed.segments.front().domain ==
                          navigation_domains::ground &&
                      routed.segments.back().domain == zeroGravity &&
                      routed.transitions.size() == 1 &&
                      routed.transitions.front().action == changeGravity &&
                      observedRadius->load(std::memory_order_relaxed) == 0.75F,
                  "agent policy compilation must constrain domains, actions and radius");

    constexpr NavAction teleport = NavAction::fromName("test.teleport");
    NavDomainTransition custom = topology.transitions().front();
    custom.action = teleport;
    ok &= require(teleport.valid() && topology.updateTransition(custom) &&
                      routes.findPath(query).query.status == PathStatus::noPath,
                  "custom traversal actions must remain agent-gated");
    static_cast<void>(query.agent.actions.allow(teleport));
    const auto customRouted = routes.findPath(query);
    ok &= require(customRouted && customRouted.transitions.size() == 1 &&
                      customRouted.transitions.front().action == teleport,
                  "application-defined actions must route without adapter changes");

    query.routing.allowedDomains =
        NavigationDomainSet{navigation_domains::ground};
    ok &= require(routes.findPath(query).query.status == PathStatus::noPath,
                  "request restrictions must narrow agent permissions");
    query.pathfinding.search.maximumExpandedNodes = 0;
    ok &= require(routes.findPath(query).query.status ==
                      PathStatus::invalidRequest,
                  "invalid pathfinding policies must fail before topology search");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
