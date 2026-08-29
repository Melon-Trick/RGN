#pragma once

#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>

#include <memory>
#include <span>
#include <unordered_map>
#include <vector>

namespace beyond_the_stars::multi_domain_detail {

struct ProviderEntry {
    NavProviderId id{};
    std::shared_ptr<const INavigationProvider> provider;
};

struct OrientedTransition {
    NavDomainTransition transition;
    NavProviderId from{};
    NavProviderId to{};
    Vec3 entry{};
    Vec3 exit{};
};

class MultiDomainGraph final {
public:
    MultiDomainGraph(
        std::vector<ProviderEntry> providers = {},
        std::vector<NavDomainTransition> transitions = {});

    [[nodiscard]] std::shared_ptr<const INavigationProvider> provider(
        NavProviderId id) const;
    [[nodiscard]] const std::vector<ProviderEntry>& providers() const noexcept {
        return providers_;
    }
    [[nodiscard]] std::vector<NavProviderId> providerIds() const;
    [[nodiscard]] const std::vector<NavDomainTransition>& transitions() const noexcept {
        return transitions_;
    }
    [[nodiscard]] const std::vector<OrientedTransition>& orientations() const noexcept {
        return orientations_;
    }
    [[nodiscard]] std::span<const std::size_t> outgoing(
        NavProviderId provider) const noexcept;

private:
    std::vector<ProviderEntry> providers_;
    std::vector<NavDomainTransition> transitions_;
    std::vector<OrientedTransition> orientations_;
    std::unordered_map<NavProviderId, std::size_t> providerIndex_;
    std::unordered_map<NavProviderId, std::vector<std::size_t>> outgoing_;
};

} // namespace beyond_the_stars::multi_domain_detail
