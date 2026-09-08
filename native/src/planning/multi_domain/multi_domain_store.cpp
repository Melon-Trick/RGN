#include <beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h>
#include <beyond_the_stars/navigation/foundation/memory/reserve_capacity.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_graph.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_store.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>
#include <vector>

namespace beyond_the_stars::multi_domain_detail {

namespace {
struct RetainedTransition {
    // Release admission after the immutable payload, including when a query outlives its planner.
    RetainedMemoryBudget::Reservation retention;
    NavDomainTransition value;
};

std::shared_ptr<const NavDomainTransition>
retainTransition(NavDomainTransition transition,
                 const std::shared_ptr<RetainedMemoryBudget>& budget) {
    RetainedMemoryBudget::Reservation retention;
    if (budget) {
        const auto capacity = transition.constraint.guidePoints.capacity();
        if (capacity
            > (std::numeric_limits<std::size_t>::max() - sizeof(RetainedTransition)) / sizeof(Vec3))
            throw foundation_detail::MemoryBudgetExceeded{};
        // Store mutex is held: do not invoke cache reclamation or foreign code here. Moving the
        // already-owned input keeps its capacity and requires no second rail allocation.
        auto admitted = budget->tryReserve(sizeof(RetainedTransition) + capacity * sizeof(Vec3));
        if (!admitted)
            throw foundation_detail::MemoryBudgetExceeded{};
        retention = std::move(*admitted);
    }
    auto owner = std::make_shared<const RetainedTransition>(
        RetainedTransition{std::move(retention), std::move(transition)});
    const auto* value = &owner->value;
    return {std::move(owner), value};
}
} // namespace

MultiDomainStore::MultiDomainStore(std::shared_ptr<RetainedMemoryBudget> budget)
    : memory_(std::move(budget)), providers_(memory_.get()), providerIndex_(memory_.get()),
      transitions_(memory_.get()), graph_(std::make_shared<const MultiDomainGraph>()) {}

void MultiDomainStore::beginTransaction() {
    std::lock_guard lock(mutex_);
    // Copy metadata only once per outer writer. Providers/meshes remain shared; rollback swaps
    // already allocated containers and never reconstructs them under allocation pressure.
    checkpoint_.emplace(Checkpoint{foundation_detail::copyWithBoundedHeadroom(providers_),
                                   providerIndex_,
                                   foundation_detail::copyWithBoundedHeadroom(transitions_)});
    // Keep the original buffers, including capacity/buckets, in the checkpoint. Restoring a
    // copy can shrink metadata and change admission/retry behavior after a refused publication.
    providers_.swap(checkpoint_->providers);
    providerIndex_.swap(checkpoint_->providerIndex);
    transitions_.swap(checkpoint_->transitions);
}

void MultiDomainStore::commitTransaction() {
    std::lock_guard lock(mutex_);
    if (!checkpoint_)
        return;
    if (publicationPending_) {
        publish();
        publicationPending_ = false;
    }
    checkpoint_.reset();
}

void MultiDomainStore::rollbackTransaction() noexcept {
    std::lock_guard lock(mutex_);
    if (!checkpoint_)
        return;
    providers_.swap(checkpoint_->providers);
    providerIndex_.swap(checkpoint_->providerIndex);
    transitions_.swap(checkpoint_->transitions);
    checkpoint_.reset();
    publicationPending_ = false;
    // IDs and revision tokens used by an aborted writer stay retired, never aliased later.
}

std::optional<NavProviderId>
MultiDomainStore::registerProvider(std::shared_ptr<const INavigationProvider> providerValue) {
    if (!providerValue || !providerValue->valid() || !providerValue->domain().valid()
        || !providerValue->bounds().valid())
        return std::nullopt;
    std::lock_guard lock(mutex_);
    if (nextProviderId_ == std::numeric_limits<NavProviderId>::max())
        return std::nullopt;
    const NavProviderId id = nextProviderId_++;
    providers_.push_back({id, std::move(providerValue)});
    providerIndex_.emplace(id, providers_.size() - 1U);
    publishOrDefer();
    return id;
}

bool MultiDomainStore::replaceProvider(NavProviderId id,
                                       std::shared_ptr<const INavigationProvider> providerValue) {
    if (!providerValue || !providerValue->valid() || !providerValue->domain().valid()
        || !providerValue->bounds().valid())
        return false;
    std::lock_guard lock(mutex_);
    const auto indexed = providerIndex_.find(id);
    if (indexed == providerIndex_.end()
        || providers_[indexed->second].provider->domain() != providerValue->domain())
        return false;
    providers_[indexed->second].provider = std::move(providerValue);
    std::erase_if(transitions_, [&](const RegisteredTransition& registered) {
        const auto& transition = *registered.data;
        return (transition.fromProvider == id || transition.toProvider == id)
               && !transitionEndpointsValid(transition);
    });
    publishOrDefer();
    return true;
}

bool MultiDomainStore::unregisterProvider(NavProviderId id) {
    std::lock_guard lock(mutex_);
    const auto indexed = providerIndex_.find(id);
    if (indexed == providerIndex_.end())
        return false;
    const std::size_t removedIndex = indexed->second;
    providers_.erase(providers_.begin() + static_cast<std::ptrdiff_t>(removedIndex));
    providerIndex_.erase(indexed);
    for (std::size_t index = removedIndex; index < providers_.size(); ++index)
        providerIndex_[providers_[index].id] = index;
    std::erase_if(transitions_, [id](const RegisteredTransition& registered) {
        const auto& transition = *registered.data;
        return transition.fromProvider == id || transition.toProvider == id;
    });
    publishOrDefer();
    return true;
}

std::shared_ptr<const INavigationProvider> MultiDomainStore::provider(NavProviderId id) const {
    return snapshot()->provider(id);
}

std::vector<NavProviderId> MultiDomainStore::providerIds() const {
    return snapshot()->providerIds();
}

std::shared_ptr<const INavigationProvider>
MultiDomainStore::currentProvider(NavProviderId id) const {
    std::lock_guard lock(mutex_);
    return providerUnlocked(id);
}

std::vector<NavProviderId> MultiDomainStore::currentProviderIds() const {
    std::lock_guard lock(mutex_);
    std::vector<NavProviderId> ids;
    ids.reserve(providers_.size());
    for (const ProviderEntry& entry : providers_)
        ids.push_back(entry.id);
    return ids;
}

std::shared_ptr<const INavigationProvider>
MultiDomainStore::providerUnlocked(NavProviderId id) const {
    const auto found = providerIndex_.find(id);
    return found == providerIndex_.end() ? nullptr : providers_[found->second].provider;
}

bool MultiDomainStore::transitionEndpointsValid(const NavDomainTransition& transition) const {
    const auto from = providerUnlocked(transition.fromProvider);
    const auto to = providerUnlocked(transition.toProvider);
    if (!from || !to || !from->bounds().contains(transition.entry, 1.0e-3F)
        || !to->bounds().contains(transition.exit, 1.0e-3F))
        return false;
    if (!transition.portal)
        return true;
    return from->bounds().contains(transition.portal->entry[0], 1.0e-3F)
           && from->bounds().contains(transition.portal->entry[1], 1.0e-3F)
           && to->bounds().contains(transition.portal->exit[0], 1.0e-3F)
           && to->bounds().contains(transition.portal->exit[1], 1.0e-3F);
}

std::optional<NavTransitionId> MultiDomainStore::addTransition(NavDomainTransition transition) {
    if (!transition.valid())
        return std::nullopt;
    std::lock_guard lock(mutex_);
    if (!transitionEndpointsValid(transition)
        || nextTransitionId_ == std::numeric_limits<NavTransitionId>::max()
        || nextTransitionRevision_ == std::numeric_limits<std::uint64_t>::max())
        return std::nullopt;
    transition.id = nextTransitionId_++;
    transitions_.push_back(
        {retainTransition(std::move(transition), memory_.budget()), nextTransitionRevision_++});
    publishOrDefer();
    return transitions_.back().data->id;
}

bool MultiDomainStore::updateTransition(NavDomainTransition transition) {
    if (transition.id == 0 || !transition.valid())
        return false;
    std::lock_guard lock(mutex_);
    const auto found = std::find_if(
        transitions_.begin(), transitions_.end(), [&](const RegisteredTransition& value) {
            return value.data->id == transition.id;
        });
    if (found == transitions_.end() || !transitionEndpointsValid(transition)
        || nextTransitionRevision_ == std::numeric_limits<std::uint64_t>::max())
        return false;
    *found = {retainTransition(std::move(transition), memory_.budget()), nextTransitionRevision_++};
    publishOrDefer();
    return true;
}

bool MultiDomainStore::removeTransition(NavTransitionId id) {
    std::lock_guard lock(mutex_);
    const std::size_t previous = transitions_.size();
    std::erase_if(transitions_,
                  [id](const RegisteredTransition& value) { return value.data->id == id; });
    if (transitions_.size() == previous)
        return false;
    publishOrDefer();
    return true;
}

std::vector<NavDomainTransition> MultiDomainStore::transitions() const {
    return transitionValues(snapshot()->transitions());
}

std::vector<NavDomainTransition> MultiDomainStore::currentTransitions() const {
    std::lock_guard lock(mutex_);
    return transitionValues(transitions_);
}

void MultiDomainStore::clear() {
    std::lock_guard lock(mutex_);
    providers_.clear();
    providerIndex_.clear();
    transitions_.clear();
    publishOrDefer();
}

std::vector<NavTransitionId>
MultiDomainStore::transitionIdsForProvider(NavProviderId providerId) const {
    std::lock_guard lock(mutex_);
    std::vector<NavTransitionId> ids;
    for (const auto& registered : transitions_) {
        const auto& transition = *registered.data;
        if (transition.fromProvider == providerId || transition.toProvider == providerId)
            ids.push_back(transition.id);
    }
    return ids;
}

std::shared_ptr<const MultiDomainGraph> MultiDomainStore::snapshot() const noexcept {
    return graph_.load();
}

void MultiDomainStore::publish() {
    graph_.store(
        std::make_shared<const MultiDomainGraph>(providers_, transitions_, memory_.budget()));
}

void MultiDomainStore::publishOrDefer() {
    if (checkpoint_) {
        publicationPending_ = true;
        return;
    }
    publish();
}

} // namespace beyond_the_stars::multi_domain_detail
