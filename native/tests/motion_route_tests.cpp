#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_corridor.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_domain_route.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/runtime/movement_controller.h>
#include <beyond_the_stars/navigation/trajectory/motion_plan.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>

namespace {
using namespace beyond_the_stars;

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

std::shared_ptr<const NavigationCorridorSnapshot> quad(float x, std::uint64_t source) {
    auto result = std::make_shared<NavigationCorridorSnapshot>();
    result->domain = navigation_domains::ground;
    result->source = source;
    result->vertices = {{x, 0, 0}, {x + 4, 0, 0}, {x + 4, 4, 0}, {x, 4, 0}};
    result->triangles = {{{0, 1, 2}}, {{0, 2, 3}}};
    result->cells = {{source, 0, 4, 4, 0, 2, false}};
    result->bakedAgentRadius = 0.3F;
    result->bakedAgentHeight = 2;
    return result;
}
} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = true;
    MultiDomainPathResult route;
    route.query.status = PathStatus::success;
    route.query.path.points = {{{1, 1, 0}}, {{3, 1, 0}}, {{7, 1, 0}}, {{9, 1, 0}}};
    route.query.path.topology = {{0, 1, quad(0, 11)}, {2, 3, quad(6, 12)}};
    route.segments = {{1, navigation_domains::ground, 0, 1}, {2, navigation_domains::ground, 2, 3}};
    TransitionTraversal departure;
    departure.transition = 17;
    departure.fromProvider = 1;
    departure.toProvider = 2;
    departure.action = NavAction::fromName("test.jump");
    departure.pathPointIndex = 2;
    departure.userData = 23;
    departure.constraint.motion = NavigationTransitionMotion::guided;
    departure.constraint.maximumSpeed = 4;
    departure.constraint.guidePoints = {{3, 1, 0}, {5, 1, 2}, {7, 1, 0}};
    route.transitions = {departure};
    auto plan = MotionPlan::buildRoute(route, 0.3F, 1.8F);
    ok &= require(plan.status() == MotionPlanStatus::composite && plan.segmentCount() == 2
                      && !plan.trajectory() && !plan.constraint() && !plan.fittingStatus(),
                  "a composite must not present a fictitious certificate across an action");
    const auto first = plan.segment(0);
    const auto second = plan.segment(1);
    ok &= require(first && second && first->status() == MotionPlanStatus::certifiedGround
                      && second->status() == MotionPlanStatus::certifiedGround,
                  "all continuous provider spans must be fitted before publication");
    ok &=
        require(plan.departure(0) && plan.departure(0)->userData == departure.userData
                    && plan.departure(0)->constraint.guidePoints == departure.constraint.guidePoints
                    && !plan.departure(1) && !plan.segment(2) && !plan.segmentRange(2),
                "departures must preserve identity, constraints, guide points and range bounds");
    ok &= require(plan.segmentRange(1)->firstPathPoint == 2 && second->path().points.size() == 2
                      && second->path().topology.front().firstPathPoint == 0,
                  "source route indices and leaf-local indices must remain distinct");
    MovementController controller;
    ok &= require(!controller.setMotionPlan(plan),
                  "a standalone controller must never walk through a composite action");
    route.transitions.front().toProvider = 99;
    ok &= require(MotionPlan::buildRoute(route, 0.3F, 1.8F).status() == MotionPlanStatus::invalid,
                  "unmatched provider/action identities must fail before fitting");
    route.transitions.front() = departure;
    route.transitions.front().traversalCost = std::numeric_limits<float>::quiet_NaN();
    ok &= require(MotionPlan::buildRoute(route, 0.3F, 1.8F).segmentCount() == 0,
                  "non-finite action costs must not enter a published plan");
    route.transitions.front() = departure;
    QueryControl cancelled;
    cancelled.cancellationFlag = std::make_shared<std::atomic_bool>(true);
    ok &= require(MotionPlan::buildRoute(route, 0.3F, 1.8F, {}, cancelled).segmentCount() == 0,
                  "cancelled preparation must never publish a partial plan");
    QueryControl expired;
    expired.deadline = std::chrono::steady_clock::now();
    ok &= require(MotionPlan::buildRoute(route, 0.3F, 1.8F, {}, expired).segmentCount() == 0,
                  "expired preparation must never publish a partial plan");
    route = {};
    plan = {};
    ok &= require(first && first->trajectory() && first->trajectory()->sample(0) && second
                      && second->trajectory() && second->trajectory()->sample(0),
                  "provider captures must survive destruction of the source route and parent plan");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
