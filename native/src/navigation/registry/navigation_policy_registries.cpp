#include <beyond_the_stars/navigation/events/navigation_event_stream.h>
#include <beyond_the_stars/navigation/pathfinding/search/navigation_path_heuristic_calculator.h>
#include <beyond_the_stars/navigation/pathfinding/search/navigation_path_traversal_cost_calculator.h>
#include <beyond_the_stars/navigation/pathfinding/search/navigation_query_filter.h>
#include <beyond_the_stars/navigation/registry/navigation_policy_registries.h>
#include <beyond_the_stars/navigation/registry/navigation_registry_handles.h>
#include <beyond_the_stars/navigation/registry/registry_event_emitter.h>
#include <beyond_the_stars/navigation/registry/slot_registry.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <utility>

namespace beyond_the_stars {

struct NavigationCostRegistry::Impl {
    explicit Impl(std::shared_ptr<NavigationEventSink> selectedEvents)
        : events(std::move(selectedEvents)) {}

    registry_detail::SlotRegistry<std::shared_ptr<const NavigationPathTraversalCostCalculator>,
                                  NavigationCostHandle>
        entries;
    std::shared_ptr<NavigationEventSink> events;
};

NavigationCostRegistry::NavigationCostRegistry(std::shared_ptr<NavigationEventSink> events)
    : impl_(std::make_unique<Impl>(std::move(events))) {}
NavigationCostRegistry::~NavigationCostRegistry() = default;
NavigationCostRegistry::NavigationCostRegistry(NavigationCostRegistry&&) noexcept = default;
NavigationCostRegistry&
NavigationCostRegistry::operator=(NavigationCostRegistry&&) noexcept = default;

std::optional<NavigationCostHandle> NavigationCostRegistry::registerCost(
    std::shared_ptr<const NavigationPathTraversalCostCalculator> cost) {
    if (!cost)
        return std::nullopt;
    const auto handle = impl_->entries.insert(std::move(cost));
    if (handle)
        registry_detail::emitRegistryEvent(impl_->events,
                                           NavigationRegistryKind::cost,
                                           NavigationRegistryEventPhase::registered,
                                           *handle);
    return handle;
}

bool NavigationCostRegistry::unregisterCost(NavigationCostHandle handle) {
    const bool removed = impl_->entries.erase(handle);
    if (removed)
        registry_detail::emitRegistryEvent(impl_->events,
                                           NavigationRegistryKind::cost,
                                           NavigationRegistryEventPhase::unregistered,
                                           handle);
    return removed;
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
    const bool hadEntries = impl_->entries.size() != 0;
    impl_->entries.clear();
    if (hadEntries)
        registry_detail::emitRegistryCleared(impl_->events, NavigationRegistryKind::cost);
}

struct NavigationConstraintRegistry::Impl {
    explicit Impl(std::shared_ptr<NavigationEventSink> selectedEvents)
        : events(std::move(selectedEvents)) {}

    registry_detail::SlotRegistry<std::shared_ptr<const NavigationQueryFilter>,
                                  NavigationConstraintHandle>
        entries;
    std::shared_ptr<NavigationEventSink> events;
};

NavigationConstraintRegistry::NavigationConstraintRegistry(
    std::shared_ptr<NavigationEventSink> events)
    : impl_(std::make_unique<Impl>(std::move(events))) {}
NavigationConstraintRegistry::~NavigationConstraintRegistry() = default;
NavigationConstraintRegistry::NavigationConstraintRegistry(
    NavigationConstraintRegistry&&) noexcept = default;
NavigationConstraintRegistry&
NavigationConstraintRegistry::operator=(NavigationConstraintRegistry&&) noexcept = default;

std::optional<NavigationConstraintHandle> NavigationConstraintRegistry::registerConstraint(
    std::shared_ptr<const NavigationQueryFilter> constraint) {
    if (!constraint)
        return std::nullopt;
    const auto handle = impl_->entries.insert(std::move(constraint));
    if (handle)
        registry_detail::emitRegistryEvent(impl_->events,
                                           NavigationRegistryKind::constraint,
                                           NavigationRegistryEventPhase::registered,
                                           *handle);
    return handle;
}

bool NavigationConstraintRegistry::unregisterConstraint(NavigationConstraintHandle handle) {
    const bool removed = impl_->entries.erase(handle);
    if (removed)
        registry_detail::emitRegistryEvent(impl_->events,
                                           NavigationRegistryKind::constraint,
                                           NavigationRegistryEventPhase::unregistered,
                                           handle);
    return removed;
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
    const bool hadEntries = impl_->entries.size() != 0;
    impl_->entries.clear();
    if (hadEntries)
        registry_detail::emitRegistryCleared(impl_->events, NavigationRegistryKind::constraint);
}

struct NavigationHeuristicRegistry::Impl {
    explicit Impl(std::shared_ptr<NavigationEventSink> selectedEvents)
        : events(std::move(selectedEvents)) {}

    registry_detail::SlotRegistry<std::shared_ptr<const NavigationPathHeuristicCalculator>,
                                  NavigationHeuristicHandle>
        entries;
    std::shared_ptr<NavigationEventSink> events;
};

NavigationHeuristicRegistry::NavigationHeuristicRegistry(
    std::shared_ptr<NavigationEventSink> events)
    : impl_(std::make_unique<Impl>(std::move(events))) {}
NavigationHeuristicRegistry::~NavigationHeuristicRegistry() = default;
NavigationHeuristicRegistry::NavigationHeuristicRegistry(NavigationHeuristicRegistry&&) noexcept =
    default;
NavigationHeuristicRegistry&
NavigationHeuristicRegistry::operator=(NavigationHeuristicRegistry&&) noexcept = default;

std::optional<NavigationHeuristicHandle> NavigationHeuristicRegistry::registerHeuristic(
    std::shared_ptr<const NavigationPathHeuristicCalculator> heuristic) {
    if (!heuristic)
        return std::nullopt;
    const auto handle = impl_->entries.insert(std::move(heuristic));
    if (handle)
        registry_detail::emitRegistryEvent(impl_->events,
                                           NavigationRegistryKind::heuristic,
                                           NavigationRegistryEventPhase::registered,
                                           *handle);
    return handle;
}

bool NavigationHeuristicRegistry::unregisterHeuristic(NavigationHeuristicHandle handle) {
    const bool removed = impl_->entries.erase(handle);
    if (removed)
        registry_detail::emitRegistryEvent(impl_->events,
                                           NavigationRegistryKind::heuristic,
                                           NavigationRegistryEventPhase::unregistered,
                                           handle);
    return removed;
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
    const bool hadEntries = impl_->entries.size() != 0;
    impl_->entries.clear();
    if (hadEntries)
        registry_detail::emitRegistryCleared(impl_->events, NavigationRegistryKind::heuristic);
}

} // namespace beyond_the_stars
