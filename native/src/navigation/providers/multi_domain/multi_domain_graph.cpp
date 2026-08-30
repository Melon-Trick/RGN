#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>
#include <beyond_the_stars/navigation/providers/multi_domain/multi_domain_graph.h>
#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>

#include <cstddef>
#include <memory>
#include <span>
#include <utility>
#include <vector>

namespace beyond_the_stars::multi_domain_detail {

MultiDomainGraph::MultiDomainGraph(std::vector<ProviderEntry> providers,
                                   std::vector<NavDomainTransition> transitions)
    : providers_(std::move(providers)), transitions_(std::move(transitions)) {
    providerIndex_.reserve(providers_.size());
    for (std::size_t index = 0; index < providers_.size(); ++index)
        providerIndex_.emplace(providers_[index].id, index);

    orientations_.reserve(transitions_.size() * 2U);
    for (const NavDomainTransition& transition : transitions_) {
        if (!transition.enabled)
            continue;
        const std::size_t forward = orientations_.size();
        orientations_.push_back({transition,
                                 transition.fromProvider,
                                 transition.toProvider,
                                 transition.entry,
                                 transition.exit});
        outgoing_[transition.fromProvider].push_back(forward);
        if (!transition.bidirectional)
            continue;
        const std::size_t reverse = orientations_.size();
        orientations_.push_back({transition,
                                 transition.toProvider,
                                 transition.fromProvider,
                                 transition.exit,
                                 transition.entry});
        outgoing_[transition.toProvider].push_back(reverse);
    }
}

std::shared_ptr<const INavigationProvider> MultiDomainGraph::provider(NavProviderId id) const {
    const auto found = providerIndex_.find(id);
    return found == providerIndex_.end() ? nullptr : providers_[found->second].provider;
}

std::vector<NavProviderId> MultiDomainGraph::providerIds() const {
    std::vector<NavProviderId> result;
    result.reserve(providers_.size());
    for (const ProviderEntry& entry : providers_)
        result.push_back(entry.id);
    return result;
}

std::span<const std::size_t> MultiDomainGraph::outgoing(NavProviderId providerId) const noexcept {
    const auto found = outgoing_.find(providerId);
    return found == outgoing_.end() ? std::span<const std::size_t>{}
                                    : std::span<const std::size_t>{found->second};
}

} // namespace beyond_the_stars::multi_domain_detail
