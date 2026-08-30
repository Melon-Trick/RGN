#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_planner.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/runtime/navigation_resolution_system.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <span>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {
bool overlapsInterior(const Aabb& first, const Aabb& second) {
    constexpr float epsilon = 1.0e-6F;
    return first.min.x < second.max.x - epsilon && first.max.x > second.min.x + epsilon
           && first.min.y < second.max.y - epsilon && first.max.y > second.min.y + epsilon
           && first.min.z < second.max.z - epsilon && first.max.z > second.min.z + epsilon;
}
} // namespace
bool NavigationResolutionRegion::valid() const noexcept {
    return bounds.valid() && std::isfinite(settings.voxelSize) && settings.voxelSize > 0.0F
           && std::isfinite(settings.obstaclePadding) && settings.obstaclePadding >= 0.0F
           && settings.maximumVoxelCount > 0
           && settings.maximumPropagatedDistanceFieldVoxelCount > 0
           && std::isfinite(settings.maximumPropagatedDistance)
           && settings.maximumPropagatedDistance >= 0.0F;
}
bool NavigationResolutionBuildSettings::valid() const noexcept {
    return maximumRegions > 0 && std::isfinite(maximumConnectionGap)
           && maximumConnectionGap >= 0.0F;
}
struct NavigationResolutionSystem::Implementation {
    mutable std::shared_mutex mutex;
    std::vector<NavigationResolutionRegion> regions;
    std::vector<std::shared_ptr<const Volume>> volumes;
    NavigationResolutionBuildSettings settings;
    std::uint64_t generation{1};
};
NavigationResolutionSystem::NavigationResolutionSystem()
    : implementation_(std::make_unique<Implementation>()) {}
NavigationResolutionSystem::~NavigationResolutionSystem() = default;
NavigationResolutionSystem::NavigationResolutionSystem(NavigationResolutionSystem&&) noexcept =
    default;
NavigationResolutionSystem&
NavigationResolutionSystem::operator=(NavigationResolutionSystem&&) noexcept = default;
NavigationResolutionBuildResult
NavigationResolutionSystem::build(const GeometryProvider& geometry,
                                  std::span<const NavigationResolutionRegion> regions,
                                  NavigationResolutionBuildSettings settings) {
    if (!implementation_ || !settings.valid() || regions.empty())
        return {NavigationResolutionBuildStatus::invalidRegion, 0, "invalid resolution build"};
    if (regions.size() > settings.maximumRegions)
        return {NavigationResolutionBuildStatus::regionBudgetExceeded,
                0,
                "resolution region budget exceeded"};
    for (std::size_t index = 0; index < regions.size(); ++index) {
        if (!regions[index].valid())
            return {
                NavigationResolutionBuildStatus::invalidRegion, index, "invalid resolution region"};
        if (settings.rejectOverlaps)
            for (std::size_t other = 0; other < index; ++other)
                if (overlapsInterior(regions[index].bounds, regions[other].bounds))
                    return {NavigationResolutionBuildStatus::overlappingRegions,
                            index,
                            "resolution regions overlap"};
    }
    std::vector<std::shared_ptr<const Volume>> built;
    built.reserve(regions.size());
    for (const auto& region : regions) {
        auto result = Volume::build(region.bounds, geometry, region.settings);
        if (!result)
            return {NavigationResolutionBuildStatus::buildFailed, built.size(), result.message};
        built.push_back(std::move(result.volume));
    }
    std::unique_lock lock(implementation_->mutex);
    implementation_->regions.assign(regions.begin(), regions.end());
    implementation_->volumes = std::move(built);
    implementation_->settings = settings;
    ++implementation_->generation;
    return {NavigationResolutionBuildStatus::success, regions.size(), {}};
}
PathResult
NavigationResolutionSystem::findPath(Vec3 start, Vec3 goal, const QueryOptions& options) const {
    if (!implementation_)
        return {PathStatus::invalidRequest, {}, "no resolution world"};
    std::shared_lock lock(implementation_->mutex);
    return NavigationPlanner::findPath(
        std::span<const std::shared_ptr<const Volume>>(implementation_->volumes),
        start,
        goal,
        options,
        implementation_->settings.maximumConnectionGap);
}
std::shared_ptr<const Volume> NavigationResolutionSystem::volumeAt(Vec3 point) const {
    if (!implementation_)
        return {};
    std::shared_lock lock(implementation_->mutex);
    const auto found =
        std::find_if(implementation_->volumes.begin(),
                     implementation_->volumes.end(),
                     [point](const auto& volume) { return volume->contains(point); });
    return found == implementation_->volumes.end() ? nullptr : *found;
}
std::vector<std::shared_ptr<const Volume>> NavigationResolutionSystem::volumes() const {
    if (!implementation_)
        return {};
    std::shared_lock lock(implementation_->mutex);
    return implementation_->volumes;
}
std::vector<NavigationResolutionRegion> NavigationResolutionSystem::regions() const {
    if (!implementation_)
        return {};
    std::shared_lock lock(implementation_->mutex);
    return implementation_->regions;
}
std::uint64_t NavigationResolutionSystem::generation() const noexcept {
    if (!implementation_)
        return 0;
    std::shared_lock lock(implementation_->mutex);
    return implementation_->generation;
}
void NavigationResolutionSystem::clear() {
    if (!implementation_)
        return;
    std::unique_lock lock(implementation_->mutex);
    implementation_->regions.clear();
    implementation_->volumes.clear();
    ++implementation_->generation;
}
} // namespace beyond_the_stars
