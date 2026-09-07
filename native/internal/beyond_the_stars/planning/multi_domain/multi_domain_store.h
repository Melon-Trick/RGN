#pragma once

#include <beyond_the_stars/navigation/foundation/atomic_shared_ptr.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_graph.h>

#include <memory>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <vector>

namespace beyond_the_stars::multi_domain_detail {

class MultiDomainStore final {
public:
    explicit MultiDomainStore(std::shared_ptr<RetainedMemoryBudget> budget = {});

    void beginTransaction();
    void commitTransaction();
    void rollbackTransaction() noexcept;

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
    [[nodiscard]] std::shared_ptr<const INavigationProvider>
    currentProvider(NavProviderId id) const;
    [[nodiscard]] std::vector<NavProviderId> currentProviderIds() const;
    [[nodiscard]] std::vector<NavDomainTransition> currentTransitions() const;
    /// Lightweight writer metadata: no copied guide points. Includes authored and generated links.
    [[nodiscard]] std::vector<NavTransitionId>
    transitionIdsForProvider(NavProviderId provider) const;

private:
    void publishOrDefer();
    void publish();
    [[nodiscard]] std::shared_ptr<const INavigationProvider>
    providerUnlocked(NavProviderId id) const;
    [[nodiscard]] bool transitionEndpointsValid(const NavDomainTransition& transition) const;

    mutable std::mutex mutex_;
    std::shared_ptr<RetainedMemoryBudget> budget_;
    std::vector<ProviderEntry> providers_;
    std::unordered_map<NavProviderId, std::size_t> providerIndex_;
    std::vector<RegisteredTransition> transitions_;
    foundation_detail::AtomicSharedPtr<const MultiDomainGraph> graph_;
    NavProviderId nextProviderId_{1};
    NavTransitionId nextTransitionId_{1};
    std::uint64_t nextTransitionRevision_{1};
    struct Checkpoint {
        std::vector<ProviderEntry> providers;
        std::unordered_map<NavProviderId, std::size_t> providerIndex;
        std::vector<RegisteredTransition> transitions;
    };
    std::optional<Checkpoint> checkpoint_;
    bool publicationPending_{};
};

} // namespace beyond_the_stars::multi_domain_detail
