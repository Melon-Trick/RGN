#pragma once
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/core/query_policy_invocation.h>
#include <beyond_the_stars/planning/search/navigation_path_heuristic_calculator.h>
#include <beyond_the_stars/planning/search/navigation_path_traversal_cost_calculator.h>
#include <beyond_the_stars/planning/search/navigation_query_filter.h>
#include <beyond_the_stars/planning/search/search_cost.h>
#include <beyond_the_stars/world/volume/volume.h>

namespace beyond_the_stars::pathfinding_detail {
/// Synchronous adapter for legacy voxel search ports. Stack storage and aliasing shared_ptrs
/// avoid an allocation per query; executePathQuery owns its entire lifetime. Returned Paths
/// never retain QueryOptions. Legacy plugins remain composable without exposing Volume to hosts.
class VolumeQueryPolicy final : public NavigationQueryFilter,
                                public NavigationPathTraversalCostCalculator,
                                public NavigationPathHeuristicCalculator,
                                public NavigationQueryPolicy {
public:
    VolumeQueryPolicy(const Volume& volume,
                      const QueryOptions& options,
                      query_detail::QueryPolicyInvocation& invocation)
        : volume_(volume), options_(options), invocation_(invocation),
          revision_(volume.revision()) {}
    [[nodiscard]] QueryPolicyContext context(const Volume& volume, Int3 from, Int3 to) const {
        return {navigation_domains::volume,
                volume.id(),
                revision_,
                0,
                0,
                volume.voxelCenter(from),
                volume.voxelCenter(to)};
    }
    [[nodiscard]] bool allow(const Volume& volume, Int3 from, Int3 to) const noexcept override {
        return (!options_.policies.queryFilter
                || options_.policies.queryFilter->allow(volume, from, to))
               && invocation_.allows(context(volume, from, to));
    }
    [[nodiscard]] float
    costMultiplier(const Volume& volume, Int3 from, Int3 to) const noexcept override {
        return options_.policies.queryFilter
                   ? options_.policies.queryFilter->costMultiplier(volume, from, to)
                   : 1.F;
    }
    [[nodiscard]] float cost(const Volume& volume, Int3 from, Int3 to) const noexcept override {
        const float base = options_.policies.traversalCostCalculator
                               ? options_.policies.traversalCostCalculator->cost(volume, from, to)
                           : options_.traversal.fixedTraversalCost > 0
                               ? options_.traversal.fixedTraversalCost
                               : distance(volume.voxelCenter(from), volume.voxelCenter(to));
        return invocation_.evaluate(
            context(volume, from, to), QueryPolicyOperation::traversalCost, base);
    }
    [[nodiscard]] float estimate(Int3 from, Int3 to, float scale) const noexcept override {
        const float base = options_.policies.heuristicCalculator
                               ? options_.policies.heuristicCalculator->estimate(from, to, scale)
                               : estimateCost(from, to, options_.search.heuristic, scale);
        return invocation_.evaluate(
            context(volume_, from, to), QueryPolicyOperation::heuristic, base);
    }
    [[nodiscard]] QueryPolicyOperations operations() const noexcept override {
        return options_.policies.generic->operations();
    }
    [[nodiscard]] float evaluate(const QueryPolicyContext& value) const override {
        return invocation_.evaluate(value, value.operation, value.defaultValue);
    }
    [[nodiscard]] QueryOptions adapt() const {
        QueryOptions result = options_;
        // A coarse geometric proposal cannot assume host costs or restrictions. Search the full
        // fine graph when a host policy is present; all selected fine algorithms remain available.
        result.hierarchy.enabled = false;
        result.policies.generic =
            std::shared_ptr<const NavigationQueryPolicy>(options_.policies.generic, this);
        const auto& owner = options_.policies.generic;
        if (invocation_.uses(QueryPolicyOperation::filter))
            result.policies.queryFilter = std::shared_ptr<const NavigationQueryFilter>(owner, this);
        if (invocation_.uses(QueryPolicyOperation::traversalCost))
            result.policies.traversalCostCalculator =
                std::shared_ptr<const NavigationPathTraversalCostCalculator>(owner, this);
        if (invocation_.uses(QueryPolicyOperation::heuristic))
            result.policies.heuristicCalculator =
                std::shared_ptr<const NavigationPathHeuristicCalculator>(owner, this);
        return result;
    }

private:
    const Volume& volume_;
    const QueryOptions& options_;
    query_detail::QueryPolicyInvocation& invocation_;
    std::uint64_t revision_;
};
} // namespace beyond_the_stars::pathfinding_detail
