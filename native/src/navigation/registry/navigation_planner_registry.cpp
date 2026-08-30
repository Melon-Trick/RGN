#include <beyond_the_stars/navigation/events/navigation_event_stream.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_planner.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/registry/navigation_planner_registry.h>
#include <beyond_the_stars/navigation/registry/navigation_registry_handles.h>
#include <beyond_the_stars/navigation/registry/registry_event_emitter.h>
#include <beyond_the_stars/navigation/registry/slot_registry.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace beyond_the_stars {
namespace {

PathResult executeVolumePlanner(
    const void*, const Volume& volume, Vec3 start, Vec3 goal, const QueryOptions& options) {
    return NavigationPlanner::findPath(volume, start, goal, options);
}

std::string defaultPlannerName(SearchAlgorithm algorithm) {
    switch (algorithm) {
        case SearchAlgorithm::aStar:
            return "a-star";
        case SearchAlgorithm::thetaStar:
            return "theta-star";
        case SearchAlgorithm::lazyThetaStar:
            return "lazy-theta-star";
        case SearchAlgorithm::kinematicAStar:
            return "kinematic-a-star";
    }
    return {};
}

} // namespace

NavigationPlannerDescriptor makeVolumePlannerDescriptor(SearchAlgorithm algorithm,
                                                        std::string name) {
    if (name.empty())
        name = defaultPlannerName(algorithm);
    return {std::move(name), algorithm, &executeVolumePlanner, nullptr, {}};
}

struct NavigationPlannerRegistry::Impl {
    explicit Impl(std::shared_ptr<NavigationEventSink> selectedEvents)
        : events(std::move(selectedEvents)) {}

    registry_detail::SlotRegistry<NavigationPlannerDescriptor, NavigationPlannerHandle> entries;
    std::shared_ptr<NavigationEventSink> events;
};

NavigationPlannerRegistry::NavigationPlannerRegistry(std::shared_ptr<NavigationEventSink> events)
    : impl_(std::make_unique<Impl>(std::move(events))) {}

NavigationPlannerRegistry::~NavigationPlannerRegistry() = default;
NavigationPlannerRegistry::NavigationPlannerRegistry(NavigationPlannerRegistry&&) noexcept =
    default;
NavigationPlannerRegistry&
NavigationPlannerRegistry::operator=(NavigationPlannerRegistry&&) noexcept = default;

std::optional<NavigationPlannerHandle>
NavigationPlannerRegistry::registerPlanner(NavigationPlannerDescriptor descriptor) {
    if (!descriptor.valid())
        return std::nullopt;
    const auto handle = impl_->entries.insert(std::move(descriptor));
    if (handle)
        registry_detail::emitRegistryEvent(impl_->events,
                                           NavigationRegistryKind::planner,
                                           NavigationRegistryEventPhase::registered,
                                           *handle);
    return handle;
}

bool NavigationPlannerRegistry::unregisterPlanner(NavigationPlannerHandle handle) {
    const bool removed = impl_->entries.erase(handle);
    if (removed)
        registry_detail::emitRegistryEvent(impl_->events,
                                           NavigationRegistryKind::planner,
                                           NavigationRegistryEventPhase::unregistered,
                                           handle);
    return removed;
}

std::optional<NavigationPlannerDescriptor>
NavigationPlannerRegistry::resolve(NavigationPlannerHandle handle) const {
    return impl_->entries.resolve(handle);
}

bool NavigationPlannerRegistry::contains(NavigationPlannerHandle handle) const {
    return impl_->entries.contains(handle);
}

std::size_t NavigationPlannerRegistry::size() const {
    return impl_->entries.size();
}

void NavigationPlannerRegistry::clear() {
    const bool hadEntries = impl_->entries.size() != 0;
    impl_->entries.clear();
    if (hadEntries)
        registry_detail::emitRegistryCleared(impl_->events, NavigationRegistryKind::planner);
}

} // namespace beyond_the_stars
