#pragma once

#include <beyond_the_stars/navigation/foundation/atomic_shared_ptr.h>
#include <beyond_the_stars/navigation/providers/multi_domain/multi_domain_graph.h>

#include <memory>
#include <mutex>
#include <optional>
#include <vector>

namespace beyond_the_stars::multi_domain_detail {

class MultiDomainStore final {
public:
    MultiDomainStore();

    [[nodiscard]] std::optional<NavProviderId>
    registerProvider(std::shared_ptr<const INavigationProvider> provider);
    bool replaceProvider(NavProviderId id, std::shared_ptr<const INavigationProvider> provider);
    bool unregisterProvider(NavProviderId id);
    [[nodiscard]] std::shared_ptr<const INavigationProvider> provider(NavProviderId id) const;
    [[nodiscard]] std::vector<NavProviderId> providerIds() const;

    [[nodiscard]] std::optional<NavTransitionId> addTransition(NavDomainTransition transition);
    bool updateTransition(NavDomainTransition transition);
    bool removeTransition(NavTransitionId id);
    [[nodiscard]] std::vector<NavDomainTransition> transitions() const;
    void clear();

    [[nodiscard]] std::shared_ptr<const MultiDomainGraph> snapshot() const noexcept;

private:
    void publish();
    [[nodiscard]] std::shared_ptr<const INavigationProvider>
    providerUnlocked(NavProviderId id) const;
    [[nodiscard]] bool transitionEndpointsValid(const NavDomainTransition& transition) const;

    mutable std::mutex mutex_;
    std::vector<ProviderEntry> providers_;
    std::vector<NavDomainTransition> transitions_;
    foundation_detail::AtomicSharedPtr<const MultiDomainGraph> graph_;
    NavProviderId nextProviderId_{1};
    NavTransitionId nextTransitionId_{1};
};

} // namespace beyond_the_stars::multi_domain_detail
