#pragma once

#include <beyond_the_stars/navigation/registry/navigation_planner_registry.h>
#include <beyond_the_stars/navigation/registry/navigation_policy_registries.h>

#include <optional>
#include <string>
#include <string_view>

namespace beyond_the_stars {

struct NavigationPipelineRequest {
    NavigationPlannerHandle planner;
    NavigationCostHandle cost;
    NavigationConstraintHandle constraint;
    NavigationHeuristicHandle heuristic;
    QueryOptions options;
};

enum class NavigationPipelineCompileError {
    none,
    plannerNotFound,
    costNotFound,
    constraintNotFound,
    heuristicNotFound,
};

class CompiledQueryPipeline final {
public:
    [[nodiscard]] PathResult execute(const Volume& volume, Vec3 start, Vec3 goal) const;
    [[nodiscard]] std::string_view plannerName() const noexcept {
        return plannerName_;
    }
    [[nodiscard]] std::optional<SearchAlgorithm> builtInAlgorithm() const noexcept {
        return builtInAlgorithm_;
    }
    [[nodiscard]] const QueryOptions& options() const noexcept {
        return options_;
    }

private:
    friend class NavigationQueryCompiler;
    CompiledQueryPipeline(std::string plannerName,
                          NavigationPlannerFunction planner,
                          const void* plannerContext,
                          std::optional<SearchAlgorithm> builtInAlgorithm,
                          std::shared_ptr<const void> plannerLifetime,
                          QueryOptions options);

    std::string plannerName_;
    NavigationPlannerFunction planner_{};
    const void* plannerContext_{};
    std::optional<SearchAlgorithm> builtInAlgorithm_;
    std::shared_ptr<const void> plannerLifetime_;
    QueryOptions options_;
};

struct NavigationPipelineCompileResult {
    std::optional<CompiledQueryPipeline> pipeline;
    NavigationPipelineCompileError error{NavigationPipelineCompileError::none};
    std::string message;

    [[nodiscard]] explicit operator bool() const noexcept {
        return pipeline.has_value() && error == NavigationPipelineCompileError::none;
    }
};

class NavigationQueryCompiler final {
public:
    NavigationQueryCompiler(const NavigationPlannerRegistry& planners,
                            const NavigationCostRegistry& costs,
                            const NavigationConstraintRegistry& constraints,
                            const NavigationHeuristicRegistry& heuristics) noexcept
        : planners_(&planners), costs_(&costs), constraints_(&constraints),
          heuristics_(&heuristics) {}

    [[nodiscard]] NavigationPipelineCompileResult
    compile(const NavigationPipelineRequest& request) const;

private:
    const NavigationPlannerRegistry* planners_{};
    const NavigationCostRegistry* costs_{};
    const NavigationConstraintRegistry* constraints_{};
    const NavigationHeuristicRegistry* heuristics_{};
};

} // namespace beyond_the_stars
