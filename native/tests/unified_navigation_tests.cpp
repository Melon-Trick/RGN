#include <BeyondTheStars/Navigation/Navigation.h>

#include <cstdlib>
#include <cmath>
#include <iostream>
#include <memory>
#include <utility>

namespace {
bool require(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}

class BoxProvider final : public beyond_the_stars::INavigationProvider {
public:
    BoxProvider(beyond_the_stars::NavDomain domain,
                beyond_the_stars::Aabb bounds)
        : domain_(domain), bounds_(bounds) {}

    beyond_the_stars::NavDomain domain() const noexcept override {
        return domain_;
    }
    bool valid() const noexcept override { return bounds_.valid(); }
    beyond_the_stars::Aabb bounds() const noexcept override { return bounds_; }
    beyond_the_stars::PathResult findPath(
        beyond_the_stars::Vec3 start, beyond_the_stars::Vec3 goal,
        const beyond_the_stars::QueryOptions&) const override {
        using namespace beyond_the_stars;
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
};
}

int main() {
    using namespace beyond_the_stars;
    bool ok = true;
    UnifiedNavigationSystem navigation;
    constexpr NavDomain zeroGravity =
        NavDomain::fromName("test.zero-gravity");
    ok &= require(
        zeroGravity.valid() &&
            zeroGravity == NavDomain::fromName("test.zero-gravity") &&
            zeroGravity != navigation_domains::volume &&
            !NavigationDomainSet::all().allows({}),
        "named domains must be stable, distinct and reject invalid identifiers");
    ok &= require(
        !navigation.registerProvider(std::make_shared<BoxProvider>(
            NavDomain{}, Aabb{{-1.0F, -1.0F, -1.0F},
                              {1.0F, 1.0F, 1.0F}})),
        "providers must publish a valid navigation domain");
    const auto ground = navigation.registerProvider(std::make_shared<BoxProvider>(
        navigation_domains::ground,
        Aabb{{-4.0F,-2.0F,-2.0F},{0.0F,2.0F,2.0F}}));
    const auto volume = navigation.registerProvider(std::make_shared<BoxProvider>(
        zeroGravity,
        Aabb{{0.0F,-2.0F,-2.0F},{4.0F,2.0F,2.0F}}));
    if (!ground || !volume) return EXIT_FAILURE;

    NavDomainTransition invalid;
    invalid.fromProvider = *ground;
    invalid.toProvider = *volume;
    invalid.entry = {-5.0F,0.0F,0.0F};
    invalid.exit = {0.25F,0.0F,0.0F};
    ok &= require(!navigation.addTransition(invalid),
                  "transition endpoints outside their providers must be rejected");

    NavDomainTransition gravity;
    gravity.fromProvider = *ground;
    gravity.toProvider = *volume;
    gravity.entry = {-0.25F,0.0F,0.0F};
    gravity.exit = {0.25F,0.0F,0.0F};
    constexpr NavAction changeGravity =
        NavAction::fromName("test.change-gravity");
    gravity.action = changeGravity;
    const auto gravityId = navigation.addTransition(gravity);
    ok &= require(gravityId.has_value(),
                  "valid action-gated transitions must be registered");

    UnifiedNavigationQuery query;
    query.start = {-3.0F,0.0F,0.0F};
    query.goal = {3.0F,0.0F,0.0F};
    ok &= require(navigation.findPath(query).query.status == PathStatus::noPath,
                  "a walking agent must not enter a volumetric provider");

    static_cast<void>(query.agent.domains.allow(zeroGravity));
    ok &= require(navigation.findPath(query).query.status == PathStatus::noPath,
                  "domain access must not bypass a transition action capability");
    static_cast<void>(query.agent.actions.allow(changeGravity));
    const auto routed = navigation.findPath(query);
    ok &= require(routed && routed.segments.size() == 2 &&
                      routed.segments.front().domain ==
                          navigation_domains::ground &&
                      routed.segments.back().domain == zeroGravity &&
                      routed.transitions.size() == 1 &&
                      routed.transitions.front().action == changeGravity,
                  "one query must select providers from the agent permissions");

    constexpr NavAction teleport =
        NavAction::fromName("test.teleport");
    NavDomainTransition custom = navigation.transitions().front();
    custom.action = teleport;
    ok &= require(teleport.valid() && navigation.updateTransition(custom) &&
                      navigation.findPath(query).query.status ==
                          PathStatus::noPath,
                  "custom traversal actions must remain agent-gated");
    static_cast<void>(query.agent.actions.allow(teleport));
    const auto customRouted = navigation.findPath(query);
    ok &= require(customRouted && customRouted.transitions.size() == 1 &&
                      customRouted.transitions.front().action == teleport,
                  "application-defined traversal actions must route without core changes");

    query.routing.allowedDomains =
        NavigationDomainSet{navigation_domains::ground};
    ok &= require(navigation.findPath(query).query.status == PathStatus::noPath,
                  "explicit domain restrictions must narrow agent permissions");

    NavigationAgentProfile directionalAgent;
    directionalAgent.domains =
        NavigationDomainSet{zeroGravity};
    directionalAgent.maximumSpeed = 4.0F;
    directionalAgent.maximumAcceleration = 10.0F;
    directionalAgent.maximumTurnRateRadians = 1.57079632679489661923F;
    directionalAgent.moveOnlyInFacingDirection = true;
    MovementController controller(directionalAgent);
    Path movementPath;
    movementPath.points = {{{0.0F,0.0F,0.0F}}, {{0.0F,10.0F,0.0F}}};
    ok &= require(controller.setPath(movementPath),
                  "valid paths must feed the vector movement controller");
    MovementState state;
    const auto command = controller.update(state, 0.5F);
    ok &= require(command.valid && command.desiredForward.x > 0.70F &&
                      command.desiredForward.y > 0.70F &&
                      command.desiredDirection.finite() &&
                      command.desiredVelocity.finite() &&
                      std::abs(dot(command.desiredForward,
                                   command.desiredUp)) < 0.001F &&
                      command.desiredAcceleration.length() <= 10.001F,
                  "forward-only motion must rotate its direction within turn and acceleration limits");

    directionalAgent.moveOnlyInFacingDirection = false;
    MovementController omnidirectional(directionalAgent);
    ok &= require(omnidirectional.setPath(std::move(movementPath)),
                  "omnidirectional controller fixture must accept the path");
    const auto direct = omnidirectional.update(state, 0.5F);
    ok &= require(direct.valid && direct.desiredForward.y > 0.99F &&
                      std::abs(direct.desiredForward.x) < 0.01F,
                  "independent movement must use the path direction directly");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
