#pragma once

#include <BeyondTheStars/Navigation/Foundation/NavigationAction.h>
#include <BeyondTheStars/Navigation/Foundation/NavigationCapabilities.h>
#include <BeyondTheStars/Navigation/Providers/INavigationProvider.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <shared_mutex>
#include <vector>

namespace beyond_the_stars {

using NavProviderId = std::uint64_t;
using NavTransitionId = std::uint64_t;

struct NavDomainTransition {
    NavTransitionId id{};
    NavProviderId fromProvider{};
    NavProviderId toProvider{};
    Vec3 entry{};
    Vec3 exit{};
    NavAction action{NavAction::none};
    NavCapabilityMask requiredCapabilities{};
    float traversalCost{};
    bool bidirectional{};
    bool enabled{true};
    std::uint64_t userData{};

    [[nodiscard]] bool valid() const noexcept;
};

struct DomainSegment {
    NavProviderId provider{};
    NavDomain domain{NavDomain::custom};
    std::size_t firstPathPoint{};
    std::size_t lastPathPoint{};
};

struct TransitionTraversal {
    NavTransitionId transition{};
    NavProviderId fromProvider{};
    NavProviderId toProvider{};
    NavAction action{NavAction::none};
    std::size_t pathPointIndex{};
    float traversalCost{};
    std::uint64_t userData{};
};

struct MultiDomainSettings {
    std::size_t maximumHighLevelExpansions{1'024};
    std::size_t maximumTransitions{4'096};
    NavDomainMask allowedDomains{allNavDomains};
    NavCapabilityMask capabilities{allNavCapabilities};

    [[nodiscard]] bool valid() const noexcept {
        return maximumHighLevelExpansions > 0 && maximumTransitions > 0 &&
               allowedDomains != 0 && (allowedDomains & ~allNavDomains) == 0 &&
               (capabilities & ~allNavCapabilities) == 0;
    }
};

struct MultiDomainPathResult {
    PathResult query{};
    std::vector<DomainSegment> segments;
    std::vector<TransitionTraversal> transitions;
    std::size_t highLevelExpansions{};

    [[nodiscard]] explicit operator bool() const noexcept {
        return static_cast<bool>(query);
    }
};

class MultiDomainPlanner final {
public:
    [[nodiscard]] std::optional<NavProviderId> registerProvider(
        std::shared_ptr<const INavigationProvider> provider);
    bool unregisterProvider(NavProviderId id);
    [[nodiscard]] std::shared_ptr<const INavigationProvider> provider(
        NavProviderId id) const;
    [[nodiscard]] std::vector<NavProviderId> providerIds() const;

    [[nodiscard]] std::optional<NavTransitionId> addTransition(
        NavDomainTransition transition);
    bool updateTransition(NavDomainTransition transition);
    bool removeTransition(NavTransitionId id);
    [[nodiscard]] std::vector<NavDomainTransition> transitions() const;
    void clear();

    [[nodiscard]] MultiDomainPathResult findPath(
        Vec3 start, Vec3 goal, const QueryOptions& queryOptions = {},
        const MultiDomainSettings& settings = {}) const;

private:
    struct ProviderEntry {
        NavProviderId id{};
        std::shared_ptr<const INavigationProvider> provider;
    };

    mutable std::shared_mutex mutex_;
    std::vector<ProviderEntry> providers_;
    std::vector<NavDomainTransition> transitions_;
    NavProviderId nextProviderId_{1};
    NavTransitionId nextTransitionId_{1};
};

} // namespace beyond_the_stars
