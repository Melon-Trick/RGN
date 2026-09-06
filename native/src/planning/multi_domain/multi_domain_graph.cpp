#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_graph.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <span>
#include <utility>
#include <vector>

namespace beyond_the_stars::multi_domain_detail {

std::vector<NavDomainTransition>
transitionValues(std::span<const RegisteredTransition> transitions) {
    std::vector<NavDomainTransition> result;
    result.reserve(transitions.size());
    for (const auto& transition : transitions)
        result.push_back(transition.data);
    return result;
}

MultiDomainGraph::MultiDomainGraph(std::vector<ProviderEntry> providers,
                                   std::vector<RegisteredTransition> transitions)
    : providers_(std::move(providers)), transitions_(std::move(transitions)) {
    providerIndex_.reserve(providers_.size());
    for (std::size_t index = 0; index < providers_.size(); ++index)
        providerIndex_.emplace(providers_[index].id, index);

    orientations_.reserve(transitions_.size() * 2U);
    for (const auto& registered : transitions_) {
        const auto& transition = registered.data;
        if (!transition.enabled)
            continue;
        const std::size_t forward = orientations_.size();
        orientations_.push_back({transition,
                                 transition.fromProvider,
                                 transition.toProvider,
                                 transition.entry,
                                 transition.exit,
                                 registered.revision});
        outgoing_[transition.fromProvider].push_back(forward);
        if (!transition.bidirectional)
            continue;
        const std::size_t reverse = orientations_.size();
        orientations_.push_back({transition,
                                 transition.toProvider,
                                 transition.fromProvider,
                                 transition.exit,
                                 transition.entry,
                                 registered.revision});
        // Reverse the traversal, not the authored registration. Time reversal negates/swaps
        // velocity directions while preserving constant acceleration and duration; rails reverse
        // point order. Every consumer (including C/Java route export) receives this same contract.
        auto& constraint = orientations_.back().transition.constraint;
        std::swap(constraint.entryDirection, constraint.exitDirection);
        constraint.entryDirection = constraint.entryDirection * -1.0F;
        constraint.exitDirection = constraint.exitDirection * -1.0F;
        std::ranges::reverse(constraint.guidePoints);
        outgoing_[transition.toProvider].push_back(reverse);
    }
}

bool MultiDomainGraph::transitionCurrent(const TransitionTraversal& traversal) const noexcept {
    if (traversal.transition == 0 || traversal.transitionRevision == 0 || traversal.providerLink)
        return false;
    // IDs increase at insertion; update/erase preserve order. No lookup map, geometry copy or
    // allocation is needed on the per-agent update path: O(log T) for T registered transitions.
    const auto found = std::ranges::lower_bound(
        transitions_, traversal.transition, {}, [](const RegisteredTransition& value) {
            return value.data.id;
        });
    if (found == transitions_.end() || found->data.id != traversal.transition
        || found->revision != traversal.transitionRevision || !found->data.enabled)
        return false;
    const auto& data = found->data;
    return (data.fromProvider == traversal.fromProvider && data.toProvider == traversal.toProvider)
           || (data.bidirectional && data.toProvider == traversal.fromProvider
               && data.fromProvider == traversal.toProvider);
}

const std::shared_ptr<const INavigationProvider>&
MultiDomainGraph::provider(NavProviderId id) const {
    static const std::shared_ptr<const INavigationProvider> missing;
    const auto found = providerIndex_.find(id);
    return found == providerIndex_.end() ? missing : providers_[found->second].provider;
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
