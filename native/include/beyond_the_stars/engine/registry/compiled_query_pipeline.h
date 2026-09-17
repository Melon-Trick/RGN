#pragma once

#include <beyond_the_stars/engine/registry/navigation_planner_registry.h>
#include <beyond_the_stars/engine/registry/navigation_policy_registries.h>

#include <optional>
#include <string>
#include <string_view>

namespace beyond_the_stars {

/// Registry handles and base options needed to compile a query pipeline.
struct NavigationPipelineRequest {
    NavigationPlannerHandle planner;
    NavigationCostHandle cost;
    NavigationConstraintHandle constraint;
    NavigationHeuristicHandle heuristic;
    QueryOptions options;
};

/// Failure reason produced before a compiled query can exist.
enum class NavigationPipelineCompileError {
    none,
    plannerNotFound,
    costNotFound,
    constraintNotFound,
    heuristicNotFound,
    invalidOptions,
};

/// Immutable, allocation-free query hot path resolved from plugin registries.
///
/// Compilation retains plugin lifetimes and replaces handles with direct calls, so registry
/// mutations cannot invalidate an already compiled pipeline.
class CompiledQueryPipeline final {
public:
    /// Executes the bound planner and policies against @p volume.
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

/// Compiled pipeline or an actionable handle-resolution error.
struct NavigationPipelineCompileResult {
    std::optional<CompiledQueryPipeline> pipeline;
    NavigationPipelineCompileError error{NavigationPipelineCompileError::none};
    std::string message;

    [[nodiscard]] explicit operator bool() const noexcept {
        return pipeline.has_value() && error == NavigationPipelineCompileError::none;
    }
};

/// Resolves registry handles once to create a stable CompiledQueryPipeline.
class NavigationQueryCompiler final {
public:
    /// Binds non-owning registries, which must outlive calls to compile().
    NavigationQueryCompiler(const NavigationPlannerRegistry& planners,
                            const NavigationCostRegistry& costs,
                            const NavigationConstraintRegistry& constraints,
                            const NavigationHeuristicRegistry& heuristics) noexcept
        : planners_(&planners), costs_(&costs), constraints_(&constraints),
          heuristics_(&heuristics) {}

    [[nodiscard]] NavigationPipelineCompileResult
    compile(const NavigationPipelineRequest& request) const;

    /// Binds an already resolved descriptor and retained query options without a registry.
    /// The same final compilation step is used by registry and host ABI callers.
    [[nodiscard]] static NavigationPipelineCompileResult
    compile(NavigationPlannerDescriptor planner, QueryOptions options);

private:
    const NavigationPlannerRegistry* planners_{};
    const NavigationCostRegistry* costs_{};
    const NavigationConstraintRegistry* constraints_{};
    const NavigationHeuristicRegistry* heuristics_{};
};

} // namespace beyond_the_stars
