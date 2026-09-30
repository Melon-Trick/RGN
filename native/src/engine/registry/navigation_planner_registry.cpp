#include <beyond_the_stars/engine/events/navigation_event_stream.h>
#include <beyond_the_stars/engine/registry/navigation_planner_registry.h>
#include <beyond_the_stars/engine/registry/navigation_registry_handles.h>
#include <beyond_the_stars/engine/registry/registry_event_emitter.h>
#include <beyond_the_stars/framework/registry/slot_registry.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/core/query_options.h>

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
        case SearchAlgorithm::dijkstra:
            return "dijkstra";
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
    return registry_detail::insertAndNotify(
        impl_->entries, impl_->events, NavigationRegistryKind::planner, std::move(descriptor));
}

bool NavigationPlannerRegistry::unregisterPlanner(NavigationPlannerHandle handle) {
    return registry_detail::eraseAndNotify(
        impl_->entries, impl_->events, NavigationRegistryKind::planner, handle);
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
    registry_detail::clearAndNotify(impl_->entries, impl_->events, NavigationRegistryKind::planner);
}

} // namespace beyond_the_stars
