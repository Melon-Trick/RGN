#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>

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
    auto budget = std::make_shared<RetainedMemoryBudget>(std::numeric_limits<std::size_t>::max());
    auto retainedQuery = route.query.path;
    ok &= require(retainPathCorridors(retainedQuery, *budget) && budget->sharedPayloadCount() == 2,
                  "query admission must retain both immutable provider corridors");
    auto admitted = MotionPlan::buildRoute(route, 0.3F, 1.8F, {}, {}, {}, budget);
    const auto bytes = budget->used();
    auto copied = admitted;
    auto exportedLeaf = admitted.segment(0);
    ok &= require(admitted.status() == MotionPlanStatus::composite && bytes > 0
                      && budget->sharedPayloadCount() == 2 && budget->used() == bytes
                      && exportedLeaf && exportedLeaf->trajectory(),
                  "plan copies and leaf views must share admission without charging twice");
    if (admitted.path().topology.empty()) {
        ok &= require(false, "admitted composite must preserve query topology");
    } else {
        const auto& queryOwner = retainedQuery.topology.front().geometry.snapshot;
        const auto& planOwner = admitted.path().topology.front().geometry.snapshot;
        ok &= require(!queryOwner.owner_before(planOwner) && !planOwner.owner_before(queryOwner),
                      "query and prepared plan must share the very same admitted corridor owner");
    }
    retainedQuery = {};
    ok &=
        require(exportedLeaf && controller.setMotionPlan(*exportedLeaf)
                    && &controller.path() == &exportedLeaf->path()
                    && controller.path().points.data() == exportedLeaf->path().points.data()
                    && budget->used() == bytes,
                "controller activation must share the admitted plan path without copying buffers");
    admitted = {};
    copied = {};
    ok &= require(budget->used() > 0 && budget->used() < bytes && budget->sharedPayloadCount() == 1,
                  "an exported leaf keeps only its own charge after its parent dies");
    exportedLeaf.reset();
    ok &= require(
        budget->used() > 0 && budget->sharedPayloadCount() == 1
            && controller.update(MovementState{{1, 1, 0}}, 0.05F).valid,
        "the controller must keep plan admission and geometry alive after external release");
    controller.clear();
    ok &= require(budget->used() == 0 && budget->sharedPayloadCount() == 0,
                  "last leaf owner must release its curve/path and shared corridor admission");
    auto tooSmall = std::make_shared<RetainedMemoryBudget>(bytes - 1);
    auto rejected = MotionPlan::buildRoute(route, 0.3F, 1.8F, {}, {}, {}, tooSmall);
    ok &= require(rejected.status() == MotionPlanStatus::budgetExceeded
                      && rejected.segmentCount() == 0 && rejected.path().empty()
                      && !rejected.trajectory() && tooSmall->used() == 0
                      && !controller.setMotionPlan(rejected),
                  "partial admission must roll back and never expose an executable plan");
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
