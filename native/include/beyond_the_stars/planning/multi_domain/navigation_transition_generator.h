#pragma once

#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>

#include <cstddef>
#include <span>
#include <vector>

namespace beyond_the_stars {

/// Geometric and budget policy for automatic adjacent-provider transitions.
struct NavigationTransitionGenerationSettings {
    float maximumGap{configuration::defaults::runtime::transition::maximumGap};
    float endpointInset{configuration::defaults::runtime::transition::endpointInset};
    float baseTraversalCost{};
    float costPerUnit{configuration::defaults::runtime::transition::costPerUnit};
    std::size_t maximumProviderPairs{
        configuration::defaults::runtime::transition::maximumProviderPairs};
    std::size_t maximumGeneratedTransitions{
        configuration::defaults::runtime::transition::maximumGeneratedTransitions};
    /// Optional executable action. Plain topology connections intentionally carry no action.
    NavAction action;
    bool bidirectional{true};
    bool validateEndpoints{true};
    /// Prevents geometric proximity from silently changing the locomotion domain.
    bool requireMatchingDomains{true};

    [[nodiscard]] bool valid() const noexcept;
};

/// Generated transition identifiers plus deterministic rejection counters.
struct NavigationTransitionGenerationReport {
    std::size_t consideredProviderPairs{};
    std::size_t rejectedByDistance{};
    std::size_t rejectedByValidation{};
    std::size_t rejectedByDomain{};
    std::size_t duplicateTransitions{};
    std::vector<NavTransitionId> generatedTransitions;
    bool pairBudgetExhausted{};
    bool transitionBudgetExhausted{};
};

/// Discovers short, topology-preserving links between provider boundaries.
///
/// @par Strategy and invariants
/// Generation broadphases provider bounds, validates endpoint navigability and deduplicates stable
/// directed connections. Same-domain matching is the safe default; domain changes require an
/// explicit action/constraint. Generated links augment topology and are never ordinary fly-cell
/// adjacency or substitutes for a continuous corridor.
///
/// @par Resource and failure policy
/// Pair and transition limits bound work and memory. Exhaustion is reported in
/// NavigationTransitionGenerationReport; callers may refine the spatial scope but must not publish
/// an unreported truncated graph.
class NavigationTransitionGenerator final {
public:
    /// Generates transitions and appends them to @p planner.
    [[nodiscard]] static NavigationTransitionGenerationReport
    generate(MultiDomainPlanner& planner,
             const NavigationTransitionGenerationSettings& settings = {},
             const QueryOptions& validationOptions = {});

    /// Generates only connections incident to @p provider, for incremental registration/rebuild.
    [[nodiscard]] static NavigationTransitionGenerationReport
    generateForProvider(MultiDomainPlanner& planner,
                        NavProviderId provider,
                        const NavigationTransitionGenerationSettings& settings = {},
                        const QueryOptions& validationOptions = {});

    /// Generates every connection incident to at least one provider in a single global budget.
    [[nodiscard]] static NavigationTransitionGenerationReport
    generateForProviders(MultiDomainPlanner& planner,
                         std::span<const NavProviderId> providers,
                         const NavigationTransitionGenerationSettings& settings = {},
                         const QueryOptions& validationOptions = {});
};

} // namespace beyond_the_stars
