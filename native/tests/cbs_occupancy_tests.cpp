#include <beyond_the_stars/engine/session/reservation_route_occupancy.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <array>
#include <cmath>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <new>
#include <stdexcept>
using namespace beyond_the_stars;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void check(const MotionPlan& plan, float scale) {
    const Vec3 shift{8 * scale, -4 * scale, scale};
    const auto point = [&](float x) { return shift + Vec3{x * scale, 0, 0}; };
    const std::array occupants{
        engine_detail::ReservationRouteOccupant{point(-4), point(8), {}, .25F * scale},
        engine_detail::ReservationRouteOccupant{point(2), point(2), {}, .25F * scale}};
    QueryOptions source;
    source.customPolicy(std::make_shared<NavigationQueryCallbacks>(
        NavigationQueryCallbacks{}
            .filter([](const auto&) { return false; })
            .traversalCost([](const auto& c) { return c.defaultValue; })));
    const auto stamp = plan.constraint()->stamp();
    QueryPolicyContext context{stamp.domain, stamp.source, stamp.revision};
    context.from = point(0);
    context.to = point(4);
    context.operation = QueryPolicyOperation::traversalCost;
    context.defaultValue = 4 * scale;
    RetainedMemoryBudget budget(16384), shared(16384);
    auto query =
        engine_detail::reservationOccupancyQuery(plan, source, occupants, 0, 0, budget, &shared);
    require(query && budget.used() > 0 && shared.used() >= budget.used(),
            "payload and shared-owner metadata charged");
    auto policy = query->policies.generic;
    require(std::abs(policy->evaluate(context) - 6 * scale) < .0001F * scale,
            "additive occupancy pressure");
    auto left = context, right = context;
    left.to = right.from = point(2);
    left.defaultValue = right.defaultValue = 2 * scale;
    require(std::abs(policy->evaluate(left) + policy->evaluate(right) - policy->evaluate(context))
                < .0001F * scale,
            "subdivision preserves path cost");
    auto foreign = context;
    ++foreign.revision;
    require(policy->evaluate(foreign) == foreign.defaultValue, "provider revision scoped");
    foreign = context;
    foreign.referenceFrame = 9;
    require(policy->evaluate(foreign) == foreign.defaultValue,
            "world bounds never applied in local frames");
    context.operation = QueryPolicyOperation::filter;
    context.defaultValue = 1;
    require(policy->evaluate(context) == 0, "host rejection preserved");
    RetainedMemoryBudget tiny(1);
    bool refused = false;
    try {
        static_cast<void>(
            engine_detail::reservationOccupancyQuery(plan, source, occupants, 0, 0, tiny));
    } catch (const std::bad_alloc&) {
        refused = true;
    }
    require(refused && tiny.used() == 0, "allocation refusal rolls back");
    const auto before = budget.used();
    refused = false;
    try {
        static_cast<void>(
            engine_detail::reservationOccupancyQuery(plan, source, occupants, 0, 0, budget, &tiny));
    } catch (const std::bad_alloc&) {
        refused = true;
    }
    require(refused && tiny.used() == 0 && budget.used() == before,
            "secondary ledger refusal rolls back both owners");
    auto invalid = occupants;
    invalid[1].radius = std::numeric_limits<float>::infinity();
    require(!engine_detail::reservationOccupancyQuery(plan, source, invalid, 0, 0, budget),
            "invalid body rejected");
    query.reset();
    policy.reset();
    require(budget.used() == 0 && shared.used() == 0 && shared.sharedPayloadCount() == 0,
            "last snapshot releases both ledgers and ownership registry");
}
} // namespace
int main() {
    try {
        auto built = Volume::build({{0, 0, 0}, {8, 8, 8}}, TriangleSoup{});
        require(bool(built), "volume");
        VolumeNavigationProvider provider(built.volume);
        const auto route = provider.findPath({1.5F, 1.5F, 1.5F}, {6.5F, 1.5F, 1.5F}, {});
        require(bool(route), "route");
        const auto plan = MotionPlan::buildConstrained(
            route.path, provider.captureMotionConstraint(route.path), .1F);
        for (const float scale : {.001F, 1.F, 1000.F})
            check(plan, scale);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
