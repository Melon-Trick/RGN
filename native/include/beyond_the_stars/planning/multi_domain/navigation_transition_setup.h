#pragma once
#include <beyond_the_stars/planning/multi_domain/navigation_transition_generator.h>
namespace beyond_the_stars {
/// Callback-local complete policy for automatic transitions.
class TransitionGenerationSetup final {
public:
    explicit TransitionGenerationSetup(NavigationTransitionGenerationSettings value = {})
        : value_(value) {}
    TransitionGenerationSetup& maximumGap(float value) {
        value_.maximumGap = value;
        return *this;
    }
    TransitionGenerationSetup& endpointInset(float value) {
        value_.endpointInset = value;
        return *this;
    }
    TransitionGenerationSetup& baseTraversalCost(float value) {
        value_.baseTraversalCost = value;
        return *this;
    }
    TransitionGenerationSetup& costPerUnit(float value) {
        value_.costPerUnit = value;
        return *this;
    }
    TransitionGenerationSetup& maximumProviderPairs(std::size_t value) {
        value_.maximumProviderPairs = value;
        return *this;
    }
    TransitionGenerationSetup& maximumGeneratedTransitions(std::size_t value) {
        value_.maximumGeneratedTransitions = value;
        return *this;
    }
    TransitionGenerationSetup& action(NavAction value) {
        value_.action = value;
        return *this;
    }
    TransitionGenerationSetup& bidirectional(bool value) {
        value_.bidirectional = value;
        return *this;
    }
    TransitionGenerationSetup& validateEndpoints(bool value) {
        value_.validateEndpoints = value;
        return *this;
    }
    TransitionGenerationSetup& requireMatchingDomains(bool value) {
        value_.requireMatchingDomains = value;
        return *this;
    }
    [[nodiscard]] NavigationTransitionGenerationSettings settings() const {
        return value_;
    }

private:
    NavigationTransitionGenerationSettings value_;
};
} // namespace beyond_the_stars
