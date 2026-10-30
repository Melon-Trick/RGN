#pragma once
#include <rgn/engine/session/reservation_spatial_candidate.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/core/navigation_corridor.h>
#include <rgn/planning/core/navigation_query_policy.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <functional>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>

namespace policy_detour_test {
inline bool status(const rgn::PathResult &result, rgn::PathStatus expected,
                   const char *label) {
  if (result.status == expected && result.path.points.empty())
    return true;
  std::cerr << label << ": " << static_cast<unsigned>(result.status) << ' '
            << result.message << '\n';
  return false;
}
inline std::shared_ptr<rgn::engine_detail::ReservationSpatialExclusion>
makePolicy(const rgn::GroundNavigationProvider &ground, rgn::Aabb patch,
           std::shared_ptr<const rgn::NavigationQueryPolicy> base = {}) {
  const auto surface = ground.debugSurface();
  return std::make_shared<rgn::engine_detail::ReservationSpatialExclusion>(
      std::move(base),
      rgn::TrajectoryConstraintStamp{surface->domain, surface->source,
                                     surface->revision},
      patch, 0, 0, 0);
}
inline bool guards(rgn::GroundNavigationProvider &ground, float scale) {
  using namespace rgn;
  const Aabb patch{{-.5F * scale, -.5F * scale, -scale},
                   {.5F * scale, .5F * scale, scale}};
  const Vec3 start{-2 * scale, 0, 0}, goal{2 * scale, 0, 0};
  QueryOptions options;
  auto callbacks = std::make_shared<NavigationQueryCallbacks>();
  callbacks->filter([](const QueryPolicyContext &) { return false; });
  options.customPolicy(makePolicy(ground, patch, callbacks));
  if (!status(ground.findPath(start, goal, options), PathStatus::noPath,
              "retained denial"))
    return false;
  callbacks->filter([](const QueryPolicyContext &context) {
    if (context.from.y != 0 || context.to.y != 0)
      throw std::runtime_error("refinement callback fault");
    return true;
  });
  if (!status(ground.findPath(start, goal, options), PathStatus::invalidRequest,
              "refinement fault"))
    return false;
  const auto cancelled = std::make_shared<std::atomic_bool>(false);
  options.execution.cancellationFlag = cancelled;
  callbacks->filter([&](const QueryPolicyContext &context) {
    if (context.from.y != 0 || context.to.y != 0)
      cancelled->store(true);
    return true;
  });
  if (!status(ground.findPath(start, goal, options), PathStatus::cancelled,
              "refinement cancellation"))
    return false;
  options.execution.cancellationFlag.reset();
  options.customPolicy(makePolicy(ground, patch));
  options.execution.deadline = std::chrono::steady_clock::now();
  if (!status(ground.findPath(start, goal, options), PathStatus::timedOut,
              "expired deadline"))
    return false;
  options.execution.deadline = std::chrono::steady_clock::time_point::max();
  options.execution.memoryBudget = std::make_shared<RetainedMemoryBudget>(0);
  if (!status(ground.findPath(start, goal, options), PathStatus::budgetExceeded,
              "intermediate admission"))
    return false;
  options.execution.memoryBudget.reset();
  options.postProcessing.maximumCorridorCells = 1;
  if (!status(ground.findPath(start, goal, options), PathStatus::budgetExceeded,
              "composed cells"))
    return false;
  options.postProcessing.maximumCorridorCells = 0;
  return static_cast<bool>(ground.findPath(start, goal, options));
}
inline bool workBudget() {
  using namespace rgn;
  GroundBuildSettings settings;
  settings.cellSize = .25F;
  settings.cellHeight = .125F;
  settings.agentRadius = .25F;
  settings.agentHeight = 1;
  settings.maximumGeneratedLinks = 0;
  settings.maximumVerticesPerPolygon = 3;
  const TriangleSoup floor({{{-4, -4, 0}, {4, -4, 0}, {4, 4, 0}},
                            {{-4, -4, 0}, {4, 4, 0}, {-4, 4, 0}}});
  GroundNavigationProvider ground;
  if (!ground.build(floor, {{-4, -4, -1}, {4, 4, 4}}, settings))
    return false;
  const Vec3 start{-2, -1, 0}, goal{2, 0, 0};
  auto exclusion = makePolicy(ground, {{-1.1F, -.85F, -1}, {-.9F, -.65F, 1}});
  QueryOptions options;
  options.customPolicy(exclusion);
  if (!ground.findPath(start, goal, options)) {
    std::cerr
        << "cumulative budget fixture has no ordinary feasible proposal\n";
    return false;
  }
  options.search.maximumExpandedNodes = 3;
  auto opaque = std::make_shared<NavigationQueryCallbacks>();
  opaque->filter([&](const QueryPolicyContext &context) {
    return exclusion->evaluate(context) == 1;
  });
  options.customPolicy(opaque);
  if (!status(ground.findPath(start, goal, options), PathStatus::noPath,
              "root fits work quota"))
    return false;
  options.customPolicy(exclusion);
  return status(ground.findPath(start, goal, options),
                PathStatus::budgetExceeded,
                "original and proposal searches share the quota");
}
class RebuildBudget final : public rgn::RetainedMemoryBudget {
public:
  RebuildBudget() : RetainedMemoryBudget(std::size_t{1024} * 1024) {}
  std::function<void()> replace;
  mutable std::optional<Reservation> blocker;

protected:
  bool reclaim(std::size_t) const override {
    blocker.reset();
    replace();
    return true;
  }
};
inline bool sourceReplacement() {
  using namespace rgn;
  GroundBuildSettings settings;
  settings.cellSize = .25F;
  settings.cellHeight = .125F;
  settings.agentRadius = .25F;
  settings.agentHeight = 1;
  settings.maximumGeneratedLinks = 0;
  const TriangleSoup floor({{{-4, -4, 0}, {4, -4, 0}, {4, 4, 0}},
                            {{-4, -4, 0}, {4, 4, 0}, {-4, 4, 0}}});
  const Aabb bounds{{-4, -4, -1}, {4, 4, 4}};
  GroundNavigationProvider ground;
  if (!ground.build(floor, bounds, settings))
    return false;
  const Aabb patch{{-.5F, -.5F, -1}, {.5F, .5F, 1}};
  QueryOptions options;
  options.customPolicy(makePolicy(ground, patch));
  auto budget = std::make_shared<RebuildBudget>();
  budget->blocker = budget->tryReserve(budget->maximum());
  bool replaced = false;
  budget->replace = [&] {
    replaced = static_cast<bool>(ground.build(floor, bounds, settings));
  };
  options.execution.memoryBudget = budget;
  if (!status(ground.findPath({-2, 0, 0}, {2, 0, 0}, options),
              PathStatus::staleVolume,
              "source replaced between retained legs") ||
      !replaced || budget->used())
    return false;
  options.execution.memoryBudget.reset();
  options.customPolicy(makePolicy(ground, patch));
  return static_cast<bool>(ground.findPath({-2, 0, 0}, {2, 0, 0}, options));
}
inline bool geometry(float scale, rgn::Vec3 offset) {
  using namespace rgn;
  GroundBuildSettings settings;
  settings.cellSize = .25F * scale;
  settings.cellHeight = .125F * scale;
  settings.agentRadius = .25F * scale;
  settings.agentHeight = scale;
  settings.maximumGeneratedLinks = 0;
  GroundNavigationProvider ground;
  const Vec3 a = offset + Vec3{-4 * scale, -4 * scale, 0},
             b = offset + Vec3{4 * scale, -4 * scale, 0};
  const Vec3 c = offset + Vec3{4 * scale, 4 * scale, 0},
             d = offset + Vec3{-4 * scale, 4 * scale, 0};
  const TriangleSoup floor({{a, b, c}, {a, c, d}});
  if (!ground.build(floor,
                    {offset + Vec3{-4 * scale, -4 * scale, -scale},
                     offset + Vec3{4 * scale, 4 * scale, 4 * scale}},
                    settings))
    return false;
  const auto surface = ground.debugSurface();
  if (!surface)
    return false;
  const TrajectoryConstraintStamp stamp{surface->domain, surface->source,
                                        surface->revision};
  const Aabb exclusion{offset + Vec3{-.5F * scale, -.5F * scale, -scale},
                       offset + Vec3{.5F * scale, .5F * scale, scale}};
  auto policy = std::make_shared<engine_detail::ReservationSpatialExclusion>(
      nullptr, stamp, exclusion, 0, 0, 0);
  for (bool vertical : {false, true}) {
    for (float sign : {-1.F, 1.F}) {
      const Vec3 start = offset + (vertical ? Vec3{0, -2 * scale * sign, 0}
                                            : Vec3{-2 * scale * sign, 0, 0});
      const Vec3 goal = offset * 2.F - start;
      for (auto algorithm :
           {SearchAlgorithm::aStar, SearchAlgorithm::dijkstra}) {
        QueryOptions options;
        options.search.algorithm = algorithm;
        options.customPolicy(policy);
        const auto result = ground.findPath(start, goal, options);
        if (!result) {
          std::cerr << "Ground policy needs a certified within-polygon detour: "
                    << result.message << '\n';
          return false;
        }
        for (std::size_t i = 1; i < result.path.points.size(); ++i) {
          auto context =
              QueryPolicyContext{stamp.domain, stamp.source, stamp.revision};
          context.operation = QueryPolicyOperation::filter;
          context.defaultValue = 1;
          context.from = result.path.points[i - 1].position;
          context.to = result.path.points[i].position;
          if (policy->evaluate(context) != 1) {
            std::cerr << "Refined path bypassed its original policy\n";
            return false;
          }
        }
        const auto estimate = ground.estimatePath(start, goal, options);
        if (!estimate || estimate.cost != result.path.cost)
          return false;
      }
    }
  }
  return offset != Vec3{} || guards(ground, scale);
}
inline bool run() {
  for (float scale : {.5F, 1.F, 2.F})
    for (const rgn::Vec3 offset : {rgn::Vec3{}, rgn::Vec3{48, -24, 0}})
      if (!geometry(scale, offset))
        return false;
  return workBudget() && sourceReplacement();
}
} // namespace policy_detour_test
