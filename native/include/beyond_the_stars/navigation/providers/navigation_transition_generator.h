#pragma once

#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>

#include <cstddef>
#include <vector>

namespace beyond_the_stars {

struct NavigationTransitionGenerationSettings {
    float maximumGap{1.0F};
    float endpointInset{0.05F};
    float baseTraversalCost{};
    float costPerUnit{1.0F};
    std::size_t maximumProviderPairs{4'096};
    std::size_t maximumGeneratedTransitions{4'096};
    NavAction action{NavAction::fromName("beyond-the-stars.transition")};
    bool bidirectional{true};
    bool validateEndpoints{true};

    [[nodiscard]] bool valid() const noexcept;
};

struct NavigationTransitionGenerationReport {
    std::size_t consideredProviderPairs{};
    std::size_t rejectedByDistance{};
    std::size_t rejectedByValidation{};
    std::size_t duplicateTransitions{};
    std::vector<NavTransitionId> generatedTransitions;
    bool pairBudgetExhausted{};
    bool transitionBudgetExhausted{};
};

class NavigationTransitionGenerator final {
public:
    [[nodiscard]] static NavigationTransitionGenerationReport
    generate(MultiDomainPlanner& planner,
             const NavigationTransitionGenerationSettings& settings = {},
             const QueryOptions& validationOptions = {});
};

} // namespace beyond_the_stars
