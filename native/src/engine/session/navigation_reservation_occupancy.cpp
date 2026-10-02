#include <beyond_the_stars/engine/session/reservation_route_occupancy.h>
#include <beyond_the_stars/framework/memory/shared_budget_allocator.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/spatial_pressure.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <utility>

namespace beyond_the_stars::engine_detail {
namespace {
class OccupancyPressure final : public NavigationQueryPolicy {
public:
    explicit OccupancyPressure(const RetainedMemoryBudget& budget)
        : regions(foundation_detail::SharedBudgetAllocator<Aabb>(&budget)),
          scopes(foundation_detail::SharedBudgetAllocator<TrajectoryConstraintStamp>(&budget)) {}
    QueryPolicyOperations operations() const noexcept override {
        return queryPolicyOperation(QueryPolicyOperation::traversalCost)
               | (base ? base->operations() : 0);
    }
    float evaluate(const QueryPolicyContext& context) const override {
        const float value = base && (base->operations() & queryPolicyOperation(context.operation))
                                ? base->evaluate(context)
                                : context.defaultValue;
        if (context.operation != QueryPolicyOperation::traversalCost || !std::isfinite(value)
            || value < 0 || context.referenceFrame || context.frameRevision
            || std::ranges::find(
                   scopes,
                   TrajectoryConstraintStamp{context.domain, context.source, context.revision})
                   == scopes.end())
            return value;
        double cost = static_cast<double>(value);
        for (const auto& region : regions)
            cost += planning_detail::spatialPressureLength(context.from, context.to, region);
        return cost <= static_cast<double>(std::numeric_limits<float>::max())
                   ? static_cast<float>(cost)
                   : std::numeric_limits<float>::quiet_NaN();
    }
    std::shared_ptr<const NavigationQueryPolicy> base;
    foundation_detail::SharedBudgetVector<Aabb> regions;
    foundation_detail::SharedBudgetVector<TrajectoryConstraintStamp> scopes;
};
} // namespace
std::optional<QueryOptions>
reservationOccupancyQuery(const MotionPlan& plan,
                          QueryOptions source,
                          std::span<const ReservationRouteOccupant> occupants,
                          std::size_t self,
                          float margin,
                          RetainedMemoryBudget& budget,
                          const RetainedMemoryBudget* shared) {
    if (self >= occupants.size() || !std::isfinite(margin) || margin < 0
        || occupants.size() > std::numeric_limits<std::size_t>::max() / 2)
        return std::nullopt;
    for (const auto& body : occupants)
        if (!body.start.finite() || !body.goal.finite() || !body.centerOffset.finite()
            || !std::isfinite(body.radius) || body.radius < 0)
            return std::nullopt;
    const auto before = budget.used();
    auto policy = std::allocate_shared<OccupancyPressure>(
        foundation_detail::SharedBudgetAllocator<OccupancyPressure>(&budget), budget);
    policy->base = source.policies.generic;
    policy->regions.reserve((occupants.size() - 1) * 2);
    for (std::size_t i = 0; i < occupants.size(); ++i) {
        if (i == self)
            continue;
        const auto& body = occupants[i];
        const float radius = body.radius + occupants[self].radius + 2 * margin;
        const Vec3 extent{radius, radius, radius};
        const auto offset = body.centerOffset - occupants[self].centerOffset;
        for (const auto anchor : {body.start, body.goal}) {
            const Aabb region{anchor + offset - extent, anchor + offset + extent};
            if (!region.valid())
                return std::nullopt;
            policy->regions.push_back(region);
        }
    }
    const auto add = [&](TrajectoryConstraintStamp stamp) {
        if (std::ranges::find(policy->scopes, stamp) == policy->scopes.end())
            policy->scopes.push_back(stamp);
    };
    for (const auto& span : plan.path().topology) {
        const auto& snapshot = span.geometry.snapshot;
        if (snapshot && !snapshot->referenceFrame && !snapshot->frameRevision)
            add({snapshot->domain, snapshot->source, snapshot->revision});
    }
    if (plan.path().topology.empty() && plan.constraint()
        && std::ranges::all_of(plan.path().points,
                               [](const auto& p) { return p.referenceFrame == 0; }))
        add(plan.constraint()->stamp());
    std::shared_ptr<const NavigationQueryPolicy> retained = std::move(policy);
    if (shared && shared != &budget) {
        retained = shared->retainShared(retained, budget.used() - before);
        if (!retained)
            throw foundation_detail::MemoryBudgetExceeded{};
    }
    source.policies.generic = std::move(retained);
    return source;
}
} // namespace beyond_the_stars::engine_detail
