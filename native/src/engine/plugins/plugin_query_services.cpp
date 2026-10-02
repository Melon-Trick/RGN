#include <rgn/engine/plugins/plugin_query_policy_context.h>
#include <rgn/engine/plugins/plugin_query_services.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_query_observer.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/search/navigation_path_heuristic_calculator.h>
#include <rgn/planning/search/navigation_path_traversal_cost_calculator.h>
#include <rgn/planning/search/navigation_query_filter.h>
#include <rgn/plugin_api.h>
#include <rgn/world/volume/volume.h>

#include <cmath>
#include <cstdint>
namespace rgn::plugin_detail {
std::uint64_t requestedQueryServices(const QueryOptions& options) noexcept {
    return (options.policies.generic ? static_cast<std::uint64_t>(RGN_QUERY_FEATURE_GENERIC_POLICY)
                                     : 0U)
           | (options.policies.heuristicCalculator
                  ? static_cast<std::uint64_t>(RGN_QUERY_FEATURE_HEURISTIC_CALLBACK)
                  : 0U)
           | (options.policies.traversalCostCalculator
                  ? static_cast<std::uint64_t>(RGN_QUERY_FEATURE_TRAVERSAL_COST_CALLBACK)
                  : 0U)
           | (options.policies.queryFilter
                  ? static_cast<std::uint64_t>(RGN_QUERY_FEATURE_FILTER_CALLBACK)
                  : 0U)
           | (options.execution.observer ? static_cast<std::uint64_t>(RGN_QUERY_FEATURE_OBSERVATION)
                                         : 0U);
}
QueryServices::QueryServices(const QueryOptions& options, const Volume* volume)
    : options_(options), volume_(volume),
      policy_(options.policies.generic.get(), &options.execution),
      view_{sizeof(RgnPluginQueryServices),
            RGN_PLUGIN_STRUCT_VERSION_1,
            this,
            requestedQueryServices(options),
            &evaluatePolicy,
            &evaluateVoxel,
            &expanded} {}
RgnPluginStatus
QueryServices::evaluatePolicy(void* context, const RgnQueryPolicyContext* value, float* output) {
    auto& state = *static_cast<QueryServices*>(context);
    const auto input = abi_detail::readPolicyContext(value);
    if (!input || !output || state.failed())
        return state.reject();
    const float result = state.policy_.evaluate(*input, input->operation, input->defaultValue);
    if (!std::isfinite(result))
        return state.reject();
    *output = result;
    return RGN_PLUGIN_SUCCESS;
}
RgnPluginStatus QueryServices::evaluateVoxel(void* context,
                                             std::uint32_t operation,
                                             RgnPluginInt3 first,
                                             RgnPluginInt3 last,
                                             float defaultValue,
                                             float* output) {
    auto& state = *static_cast<QueryServices*>(context);
    if (!output || state.failed() || !state.volume_ || operation > RGN_PLUGIN_VOXEL_COST_MULTIPLIER
        || !std::isfinite(defaultValue) || defaultValue < 0)
        return state.reject();
    const Int3 from{first.x, first.y, first.z}, to{last.x, last.y, last.z};
    if (!state.volume_->contains(from) || !state.volume_->contains(to))
        return state.reject();
    const auto& policies = state.options_.policies;
    const NavigationQueryFilter* filter = policies.queryFilter.get();
    const NavigationPathTraversalCostCalculator* cost = policies.traversalCostCalculator.get();
    const NavigationPathHeuristicCalculator* heuristic = policies.heuristicCalculator.get();
    float result = defaultValue;
    switch (operation) {
        case RGN_QUERY_POLICY_FILTER:
            if (defaultValue != 0 && defaultValue != 1)
                return state.reject();
            if (filter)
                result = filter->allow(*state.volume_, from, to) ? 1.F : 0.F;
            break;
        case RGN_QUERY_POLICY_TRAVERSAL_COST:
            if (cost)
                result = cost->cost(*state.volume_, from, to);
            break;
        case RGN_QUERY_POLICY_HEURISTIC:
            if (heuristic)
                result = heuristic->estimate(from, to, state.volume_->voxelSize());
            break;
        case RGN_PLUGIN_VOXEL_COST_MULTIPLIER:
            if (filter)
                result = filter->costMultiplier(*state.volume_, from, to);
            break;
        default:
            return state.reject();
    }
    if (!std::isfinite(result) || result < 0)
        return state.reject();
    *output = result;
    return RGN_PLUGIN_SUCCESS;
}
RgnPluginStatus QueryServices::expanded(void* context, RgnPluginInt3 coordinate, float cost) {
    auto& state = *static_cast<QueryServices*>(context);
    if (state.failed() || !std::isfinite(cost) || cost < 0 || !state.volume_
        || !state.volume_->contains(Int3{coordinate.x, coordinate.y, coordinate.z}))
        return state.reject();
    NavigationQueryObserver* observer = state.options_.execution.observer.get();
    if (observer)
        observer->expanded(state.volume_->id(), {coordinate.x, coordinate.y, coordinate.z}, cost);
    return RGN_PLUGIN_SUCCESS;
}
} // namespace rgn::plugin_detail
