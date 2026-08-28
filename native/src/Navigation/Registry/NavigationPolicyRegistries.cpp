#include <BeyondTheStars/Navigation/Registry/NavigationPolicyRegistries.h>

#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationPathHeuristicCalculator.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationPathTraversalCostCalculator.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationQueryFilter.h>
#include <BeyondTheStars/Navigation/Registry/SlotRegistry.h>

#include <utility>

namespace beyond_the_stars {

struct NavigationCostRegistry::Impl {
    registry_detail::SlotRegistry<
        std::shared_ptr<const NavigationPathTraversalCostCalculator>,
        NavigationCostHandle> entries;
};

NavigationCostRegistry::NavigationCostRegistry()
    : impl_(std::make_unique<Impl>()) {}
NavigationCostRegistry::~NavigationCostRegistry() = default;
NavigationCostRegistry::NavigationCostRegistry(
    NavigationCostRegistry&&) noexcept = default;
NavigationCostRegistry& NavigationCostRegistry::operator=(
    NavigationCostRegistry&&) noexcept = default;

std::optional<NavigationCostHandle> NavigationCostRegistry::registerCost(
    std::shared_ptr<const NavigationPathTraversalCostCalculator> cost) {
    if (!cost) return std::nullopt;
    return impl_->entries.insert(std::move(cost));
}

bool NavigationCostRegistry::unregisterCost(NavigationCostHandle handle) {
    return impl_->entries.erase(handle);
}

std::shared_ptr<const NavigationPathTraversalCostCalculator>
NavigationCostRegistry::resolve(NavigationCostHandle handle) const {
    const auto resolved = impl_->entries.resolve(handle);
    return resolved ? *resolved : nullptr;
}

std::size_t NavigationCostRegistry::size() const {
    return impl_->entries.size();
}

void NavigationCostRegistry::clear() {
    impl_->entries.clear();
}

struct NavigationConstraintRegistry::Impl {
    registry_detail::SlotRegistry<
        std::shared_ptr<const NavigationQueryFilter>, NavigationConstraintHandle>
        entries;
};

NavigationConstraintRegistry::NavigationConstraintRegistry()
    : impl_(std::make_unique<Impl>()) {}
NavigationConstraintRegistry::~NavigationConstraintRegistry() = default;
NavigationConstraintRegistry::NavigationConstraintRegistry(
    NavigationConstraintRegistry&&) noexcept = default;
NavigationConstraintRegistry& NavigationConstraintRegistry::operator=(
    NavigationConstraintRegistry&&) noexcept = default;

std::optional<NavigationConstraintHandle>
NavigationConstraintRegistry::registerConstraint(
    std::shared_ptr<const NavigationQueryFilter> constraint) {
    if (!constraint) return std::nullopt;
    return impl_->entries.insert(std::move(constraint));
}

bool NavigationConstraintRegistry::unregisterConstraint(
    NavigationConstraintHandle handle) {
    return impl_->entries.erase(handle);
}

std::shared_ptr<const NavigationQueryFilter>
NavigationConstraintRegistry::resolve(NavigationConstraintHandle handle) const {
    const auto resolved = impl_->entries.resolve(handle);
    return resolved ? *resolved : nullptr;
}

std::size_t NavigationConstraintRegistry::size() const {
    return impl_->entries.size();
}

void NavigationConstraintRegistry::clear() {
    impl_->entries.clear();
}

struct NavigationHeuristicRegistry::Impl {
    registry_detail::SlotRegistry<
        std::shared_ptr<const NavigationPathHeuristicCalculator>,
        NavigationHeuristicHandle> entries;
};

NavigationHeuristicRegistry::NavigationHeuristicRegistry()
    : impl_(std::make_unique<Impl>()) {}
NavigationHeuristicRegistry::~NavigationHeuristicRegistry() = default;
NavigationHeuristicRegistry::NavigationHeuristicRegistry(
    NavigationHeuristicRegistry&&) noexcept = default;
NavigationHeuristicRegistry& NavigationHeuristicRegistry::operator=(
    NavigationHeuristicRegistry&&) noexcept = default;

std::optional<NavigationHeuristicHandle>
NavigationHeuristicRegistry::registerHeuristic(
    std::shared_ptr<const NavigationPathHeuristicCalculator> heuristic) {
    if (!heuristic) return std::nullopt;
    return impl_->entries.insert(std::move(heuristic));
}

bool NavigationHeuristicRegistry::unregisterHeuristic(
    NavigationHeuristicHandle handle) {
    return impl_->entries.erase(handle);
}

std::shared_ptr<const NavigationPathHeuristicCalculator>
NavigationHeuristicRegistry::resolve(NavigationHeuristicHandle handle) const {
    const auto resolved = impl_->entries.resolve(handle);
    return resolved ? *resolved : nullptr;
}

std::size_t NavigationHeuristicRegistry::size() const {
    return impl_->entries.size();
}

void NavigationHeuristicRegistry::clear() {
    impl_->entries.clear();
}

} // namespace beyond_the_stars
