#include <BeyondTheStars/Navigation/Registry/NavigationPlannerRegistry.h>

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationVolumePathfinder.h>
#include <BeyondTheStars/Navigation/Registry/SlotRegistry.h>

#include <utility>

namespace beyond_the_stars {
namespace {

PathResult executeVolumePlanner(
    const Volume& volume, Vec3 start, Vec3 goal,
    const QueryOptions& options) {
    return NavigationVolumePathfinder{}.find(volume, start, goal, options);
}

std::string defaultPlannerName(SearchAlgorithm algorithm) {
    switch (algorithm) {
    case SearchAlgorithm::aStar: return "a-star";
    case SearchAlgorithm::thetaStar: return "theta-star";
    case SearchAlgorithm::lazyThetaStar: return "lazy-theta-star";
    case SearchAlgorithm::kinematicAStar: return "kinematic-a-star";
    }
    return {};
}

} // namespace

NavigationPlannerDescriptor makeVolumePlannerDescriptor(
    SearchAlgorithm algorithm, std::string name) {
    if (name.empty()) name = defaultPlannerName(algorithm);
    return {std::move(name), algorithm, &executeVolumePlanner, {}};
}

struct NavigationPlannerRegistry::Impl {
    registry_detail::SlotRegistry<
        NavigationPlannerDescriptor, NavigationPlannerHandle> entries;
};

NavigationPlannerRegistry::NavigationPlannerRegistry()
    : impl_(std::make_unique<Impl>()) {}

NavigationPlannerRegistry::~NavigationPlannerRegistry() = default;
NavigationPlannerRegistry::NavigationPlannerRegistry(
    NavigationPlannerRegistry&&) noexcept = default;
NavigationPlannerRegistry& NavigationPlannerRegistry::operator=(
    NavigationPlannerRegistry&&) noexcept = default;

std::optional<NavigationPlannerHandle>
NavigationPlannerRegistry::registerPlanner(
    NavigationPlannerDescriptor descriptor) {
    if (!descriptor.valid()) return std::nullopt;
    return impl_->entries.insert(std::move(descriptor));
}

bool NavigationPlannerRegistry::unregisterPlanner(
    NavigationPlannerHandle handle) {
    return impl_->entries.erase(handle);
}

std::optional<NavigationPlannerDescriptor> NavigationPlannerRegistry::resolve(
    NavigationPlannerHandle handle) const {
    return impl_->entries.resolve(handle);
}

bool NavigationPlannerRegistry::contains(
    NavigationPlannerHandle handle) const {
    return impl_->entries.contains(handle);
}

std::size_t NavigationPlannerRegistry::size() const {
    return impl_->entries.size();
}

void NavigationPlannerRegistry::clear() {
    impl_->entries.clear();
}

} // namespace beyond_the_stars
