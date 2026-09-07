#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/navigation.h>
#include <beyond_the_stars/world/topology/navigation_transition_portal.h>

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <utility>

namespace {
using namespace beyond_the_stars;

enum class Response {
    normal,
    partial,
    snapped,
    costly,
    timeout
};

class PortalProvider final : public INavigationProvider {
public:
    PortalProvider(Aabb bounds, Response response) : bounds_(bounds), response_(response) {}
    NavDomain domain() const noexcept override {
        return navigation_domains::ground;
    }
    bool valid() const noexcept override {
        return true;
    }
    Aabb bounds() const noexcept override {
        return bounds_;
    }
    PathResult findPath(Vec3 start, Vec3 goal, const QueryOptions&) const override {
        if (!bounds_.contains(start) || !bounds_.contains(goal))
            return {PathStatus::noPath, {}, "outside test provider"};
        const bool refined = goal.x == 10.0F && goal.y != 4.0F;
        if (refined && response_ == Response::timeout)
            return {PathStatus::timedOut, {}, "test deadline"};
        Path path;
        path.points = {{start}, {goal}};
        if (refined && response_ == Response::snapped)
            path.points.back().position.y = 4.0F;
        path.length = distance(start, path.points.back().position);
        path.cost = refined && response_ == Response::costly ? 1'000.0F : path.length;
        return {refined && response_ == Response::partial ? PathStatus::partial
                                                          : PathStatus::success,
                std::move(path),
                {}};
    }

private:
    Aabb bounds_;
    Response response_;
};

bool require(bool value, const char* message) {
    if (!value)
        std::cerr << message << '\n';
    return value;
}

bool run(Response response, bool budgeted) {
    auto budget = budgeted ? std::make_shared<RetainedMemoryBudget>(1'000'000) : nullptr;
    MultiDomainPlanner planner(NavigationTransitionGenerationSettings{}, budget);
    planner.disableAutomaticTransitions();
    const auto from = planner.registerProvider(
        std::make_shared<PortalProvider>(Aabb{{0, 0, -1}, {10, 8, 1}}, response));
    const auto to = planner.registerProvider(
        std::make_shared<PortalProvider>(Aabb{{10, 0, -1}, {20, 8, 1}}, Response::normal));
    if (!from || !to)
        return false;
    NavDomainTransition transition;
    transition.fromProvider = *from;
    transition.toProvider = *to;
    transition.entry = {10, 4, 0};
    transition.exit = transition.entry;
    transition.bidirectional = true;
    transition.portal = NavigationTransitionPortal{{Vec3{10, 8, 0}, Vec3{10, 0, 0}},
                                                   {Vec3{10, 8, 0}, Vec3{10, 0, 0}}};
    const auto id = planner.addTransition(transition);
    if (!id)
        return false;
    const auto retainedBytes = budget ? budget->used() : 0;
    const auto releaseAndCheck = [&] {
        // Queries release scratch, but the registered aperture remains admitted until removal.
        bool released = require(!budget || budget->used() == retainedBytes,
                                "portal refinement must release its admitted query scratch");
        released &= require(planner.removeTransition(*id), "registered portal must be removable");
        released &= require(!budget || budget->used() < retainedBytes,
                            "removing the last portal must release its retained payload");
        planner = MultiDomainPlanner{};
        released &= require(!budget || budget->used() == 0,
                            "destroying the planner must release its remaining index storage");
        return released;
    };
    const auto result = planner.findPath({1, 1, 0}, {19, 1, 0});
    if (response == Response::timeout) {
        bool ok = require(result.query.status == PathStatus::timedOut && result.query.path.empty(),
                          "refinement must propagate provider timeout without publishing a path");
        ok &= releaseAndCheck();
        return ok;
    }
    bool ok = require(result && result.transitions.size() == 1, "continuous query must succeed");
    if (!result || result.transitions.empty())
        return false;
    const Vec3 crossing =
        result.query.path.points[result.transitions.front().pathPointIndex].position;
    if (response == Response::normal) {
        ok &= require(std::abs(result.query.path.length - 18.0F) < 0.001F && crossing.y == 1.0F,
                      "continuous portal should remove the midpoint detour");
        const auto reverse = planner.findPath({19, 1, 0}, {1, 1, 0});
        ok &= require(reverse && std::abs(reverse.query.path.length - 18.0F) < 0.001F,
                      "reverse traversal must swap portal sides");
    } else {
        ok &= require(crossing.y == 4.0F,
                      "partial, snapped and more costly candidates must retain the valid route");
    }
    ok &= require(planner.transitions().front().entry.y == 4.0F,
                  "query-specific crossings must not mutate the shared graph");
    NavDomainTransition invalid = transition;
    invalid.portal->exit[0].x += 1.0F;
    ok &= require(!planner.addTransition(invalid), "paired aperture coordinates must coincide");
    invalid = transition;
    invalid.portal->entry[0].y = 9.0F;
    invalid.portal->exit[0].y = 9.0F;
    ok &= require(!planner.addTransition(invalid), "aperture must remain in both provider bounds");
    invalid = transition;
    invalid.traversalCost = 1.0F;
    ok &= require(!planner.addTransition(invalid), "continuous seams cannot hide action costs");
    ok &= releaseAndCheck();
    return ok;
}

} // namespace

int main() {
    bool ok = true;
    for (const Response response : {Response::normal,
                                    Response::partial,
                                    Response::snapped,
                                    Response::costly,
                                    Response::timeout})
        for (const bool budgeted : {false, true})
            ok &= run(response, budgeted);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
