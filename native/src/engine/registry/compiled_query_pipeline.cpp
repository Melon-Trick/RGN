#include <beyond_the_stars/engine/registry/compiled_query_pipeline.h>
#include <beyond_the_stars/engine/registry/navigation_planner_registry.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace beyond_the_stars {

CompiledQueryPipeline::CompiledQueryPipeline(std::string plannerName,
                                             NavigationPlannerFunction planner,
                                             const void* plannerContext,
                                             std::optional<SearchAlgorithm> builtInAlgorithm,
                                             std::shared_ptr<const void> plannerLifetime,
                                             QueryOptions options)
    : plannerName_(std::move(plannerName)), planner_(planner), plannerContext_(plannerContext),
      builtInAlgorithm_(builtInAlgorithm), plannerLifetime_(std::move(plannerLifetime)),
      options_(std::move(options)) {}

PathResult CompiledQueryPipeline::execute(const Volume& volume, Vec3 start, Vec3 goal) const {
    if (!planner_)
        return {PathStatus::invalidRequest, {}, "compiled query pipeline has no planner"};
    return planner_(plannerContext_, volume, start, goal, options_);
}

NavigationPipelineCompileResult
NavigationQueryCompiler::compile(const NavigationPipelineRequest& request) const {
    const auto planner = planners_->resolve(request.planner);
    if (!planner)
        return {{},
                NavigationPipelineCompileError::plannerNotFound,
                "navigation planner handle is stale or unknown"};

    QueryOptions options = request.options;
    if (planner->builtInAlgorithm)
        options.search.algorithm = *planner->builtInAlgorithm;

    if (request.cost.valid()) {
        options.policies.traversalCostCalculator = costs_->resolve(request.cost);
        if (!options.policies.traversalCostCalculator)
            return {{},
                    NavigationPipelineCompileError::costNotFound,
                    "navigation cost handle is stale or unknown"};
    }
    if (request.constraint.valid()) {
        options.policies.queryFilter = constraints_->resolve(request.constraint);
        if (!options.policies.queryFilter)
            return {{},
                    NavigationPipelineCompileError::constraintNotFound,
                    "navigation constraint handle is stale or unknown"};
    }
    if (request.heuristic.valid()) {
        options.policies.heuristicCalculator = heuristics_->resolve(request.heuristic);
        if (!options.policies.heuristicCalculator)
            return {{},
                    NavigationPipelineCompileError::heuristicNotFound,
                    "navigation heuristic handle is stale or unknown"};
    }

    return compile(*planner, std::move(options));
}

NavigationPipelineCompileResult
NavigationQueryCompiler::compile(NavigationPlannerDescriptor planner, QueryOptions options) {
    if (!planner.valid())
        return {{},
                NavigationPipelineCompileError::plannerNotFound,
                "invalid navigation planner descriptor"};
    if (planner.builtInAlgorithm)
        options.search.algorithm = *planner.builtInAlgorithm;
    if (!options.valid())
        return {
            {}, NavigationPipelineCompileError::invalidOptions, "invalid compiled query options"};
    return {CompiledQueryPipeline{std::move(planner.name),
                                  planner.execute,
                                  planner.context,
                                  planner.builtInAlgorithm,
                                  planner.lifetime,
                                  std::move(options)},
            NavigationPipelineCompileError::none,
            {}};
}

} // namespace beyond_the_stars
