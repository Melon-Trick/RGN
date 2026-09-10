#pragma once

#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/memory/owned_budget_memory_resource.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>

#include <cstdint>
#include <memory>
#include <span>
#include <unordered_map>
#include <vector>

namespace beyond_the_stars::multi_domain_detail {

struct ProviderEntry {
    NavProviderId id{};
    std::shared_ptr<const INavigationProvider> provider;
};

// Registration metadata, not author-supplied transition data. Kept in increasing ID order.
// Snapshots/checkpoints share immutable payloads and their admission lease; no per-direction rail.
struct RegisteredTransition {
    std::shared_ptr<const NavDomainTransition> data;
    std::uint64_t revision{};
};

[[nodiscard]] std::vector<NavDomainTransition>
transitionValues(std::span<const RegisteredTransition> transitions);

struct OrientedTransition {
    // Borrowed from this graph's immutable registration; retain the graph while using the view.
    const NavDomainTransition* transition{};
    NavProviderId from{};
    NavProviderId to{};
    Vec3 entry{};
    Vec3 exit{};
    std::uint64_t revision{};
    bool reversed{};
};

class MultiDomainGraph final {
public:
    explicit MultiDomainGraph(std::span<const ProviderEntry> providers = {},
                              std::span<const RegisteredTransition> transitions = {},
                              std::shared_ptr<RetainedMemoryBudget> budget = {});

    /// Borrowed ownership entry; callers retaining a reference must retain this graph snapshot.
    [[nodiscard]] const std::shared_ptr<const INavigationProvider>&
    provider(NavProviderId id) const;
    [[nodiscard]] std::span<const ProviderEntry> providers() const noexcept {
        return providers_;
    }
    [[nodiscard]] std::vector<NavProviderId> providerIds() const;
    [[nodiscard]] std::span<const RegisteredTransition> transitions() const noexcept {
        return transitions_;
    }
    [[nodiscard]] bool transitionCurrent(const TransitionTraversal& traversal) const noexcept;
    [[nodiscard]] std::span<const OrientedTransition> orientations() const noexcept {
        return orientations_;
    }
    [[nodiscard]] std::span<const std::size_t> outgoing(NavProviderId provider) const noexcept;

private:
    foundation_detail::OwnedBudgetMemoryResource memory_;
    foundation_detail::BudgetVector<ProviderEntry> providers_;
    foundation_detail::BudgetVector<RegisteredTransition> transitions_;
    foundation_detail::BudgetVector<OrientedTransition> orientations_;
    foundation_detail::BudgetMap<NavProviderId, std::size_t> providerIndex_;
    foundation_detail::BudgetMap<NavProviderId, foundation_detail::BudgetVector<std::size_t>>
        outgoing_;
};

} // namespace beyond_the_stars::multi_domain_detail
