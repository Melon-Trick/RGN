#pragma once
#include <beyond_the_stars/framework/memory/retained_memory_budget.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <span>

namespace beyond_the_stars {
class MotionPlan;
namespace engine_detail {
/// Frozen world-space body anchors for one group transaction; no scene identity or ordering policy.
struct ReservationRouteOccupant {
    Vec3 start, goal, centerOffset;
    float radius{};
};
/// Compose unit spatial pressure around other bodies' starts/goals for alternative fine routes.
/// The base route is unchanged. The immutable policy owns its bounded capture and forwards host
/// filters/heuristics; CBS remains the only temporal admission certificate. Only fixed-world
/// provider spans are biased; moving-frame spans retain their original policy. Returns nullopt
/// for invalid geometry. Allocation failure throws bad_alloc without changing the source query.
/// Both ledgers are charged when distinct; captured storage may outlive either ledger object.
[[nodiscard]] std::optional<QueryOptions>
reservationOccupancyQuery(const MotionPlan& plan,
                          QueryOptions source,
                          std::span<const ReservationRouteOccupant> occupants,
                          std::size_t self,
                          float margin,
                          RetainedMemoryBudget& budget,
                          const RetainedMemoryBudget* shared = nullptr);
} // namespace engine_detail
} // namespace beyond_the_stars
