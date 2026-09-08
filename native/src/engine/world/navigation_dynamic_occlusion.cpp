#include <beyond_the_stars/engine/world/navigation_dynamic_occlusion.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/navigation_shape.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/occupancy/deferred_occlusion_removal.h>
#include <beyond_the_stars/world/volume/volume.h>
#include <beyond_the_stars/world/volume/volume_mutation.h>
// NOLINTNEXTLINE(misc-include-cleaner): completes the private Volume::State used below.
#include <beyond_the_stars/world/volume/volume_state.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

namespace beyond_the_stars {

bool NavigationDynamicOcclusion::publish(std::span<Replacement> replacements) {
    if (replacements.empty())
        return true;
    std::vector<Volume*> volumes;
    volumes.reserve(replacements.size());
    for (const auto& replacement : replacements) {
        if (!replacement.owner || !replacement.owner->volume_)
            return false;
        auto* volume = replacement.owner->volume_.get();
        for (const Int3 coordinate : replacement.voxels)
            if (!volume->contains(coordinate))
                return false;
        volumes.push_back(volume);
    }
    const std::less<> before;
    std::sort(volumes.begin(), volumes.end(), before);
    volumes.erase(std::unique(volumes.begin(), volumes.end()), volumes.end());
    struct PreparedVolume {
        std::unique_lock<std::shared_mutex> lock;
        std::shared_ptr<Volume::State> generation;
        detail::OccupancyDelta delta;
    };
    std::vector<PreparedVolume> prepared;
    prepared.reserve(volumes.size());
    for (auto* volume : volumes) {
        prepared.push_back({std::unique_lock(volume->mutex_), volume->state_, {}});
        volume->collectPendingRemovals(prepared.back().delta);
    }
    for (const auto& replacement : replacements) {
        auto* volume = replacement.owner->volume_.get();
        const auto index = static_cast<std::size_t>(
            std::lower_bound(volumes.begin(), volumes.end(), volume, before) - volumes.begin());
        auto& delta = prepared[index].delta;
        const auto& previous = replacement.owner->removal_->voxels;
        for (const Int3 coordinate : previous) {
            if (replacement.voxels.contains(coordinate))
                continue;
            if (!volume->state_->dynamicOcclusionCounts.contains(coordinate))
                return false;
            delta.dynamicChanges.push_back({coordinate, -1});
        }
        for (const Int3 coordinate : replacement.voxels)
            if (!previous.contains(coordinate))
                delta.dynamicChanges.push_back({coordinate, 1});
    }
    for (std::size_t index = 0; index < volumes.size(); ++index)
        static_cast<void>(detail::VolumeMutation::apply(
            prepared[index].generation, volumes[index]->dimensions_, prepared[index].delta));

    // No allocating work below this boundary. Readers remain excluded from every affected
    // Volume until both generations and ownership have committed. Failed preparation only
    // destroys unpublished generations; it never requires an allocating rollback.
    static_assert(std::is_nothrow_swappable_v<decltype(Replacement::voxels)>);
    for (std::size_t index = 0; index < volumes.size(); ++index) {
        volumes[index]->state_.swap(prepared[index].generation);
        volumes[index]->discardPendingRemovals();
    }
    for (auto& replacement : replacements)
        replacement.owner->removal_->voxels.swap(replacement.voxels);
    return true;
}

NavigationDynamicOcclusion::Replacement::Replacement(NavigationDynamicOcclusion* value)
    : owner(value), voxels(value->removal_->voxels.get_allocator()) {}

NavigationDynamicOcclusion::NavigationDynamicOcclusion(std::shared_ptr<Volume> volume)
    : NavigationDynamicOcclusion(std::move(volume), nullptr) {}

NavigationDynamicOcclusion::NavigationDynamicOcclusion(std::shared_ptr<Volume> volume,
                                                       const RetainedMemoryBudget* budget)
    : volume_(std::move(volume)),
      removal_(volume_
                   ? std::allocate_shared<detail::DeferredOcclusionRemoval>(
                         foundation_detail::SharedBudgetAllocator<detail::DeferredOcclusionRemoval>(
                             budget),
                         budget)
                   : nullptr) {}

NavigationDynamicOcclusion::~NavigationDynamicOcclusion() {
    release();
}

NavigationDynamicOcclusion::NavigationDynamicOcclusion(NavigationDynamicOcclusion&& other) noexcept
    : volume_(std::move(other.volume_)), removal_(std::move(other.removal_)) {}

NavigationDynamicOcclusion&
NavigationDynamicOcclusion::operator=(NavigationDynamicOcclusion&& other) noexcept {
    if (this == &other)
        return *this;
    release();
    volume_ = std::move(other.volume_);
    removal_ = std::move(other.removal_);
    return *this;
}

void NavigationDynamicOcclusion::release() noexcept {
    if (clear())
        return;
    // clear() leaves both ownership and the live generation intact on refusal. Transfer the
    // already reserved node, rather than allocating a rollback or abandoning occupied cells.
    std::unique_lock lock(volume_->mutex_);
    removal_->next = std::move(volume_->pendingRemovals_);
    volume_->pendingRemovals_ = std::move(removal_);
}

const OcclusionVoxelSet& NavigationDynamicOcclusion::voxels() const {
    if (removal_)
        return removal_->voxels;
    static const OcclusionVoxelSet empty;
    return empty;
}

bool NavigationDynamicOcclusion::update(const std::vector<Int3>& occupiedVoxels) {
    if (!volume_)
        return false;
    OcclusionVoxelSet replacement(removal_->voxels.get_allocator());
    replacement.reserve(occupiedVoxels.size());
    for (const Int3 coordinate : occupiedVoxels) {
        if (!volume_->contains(coordinate))
            return false;
        replacement.insert(coordinate);
    }
    Replacement update{this, std::move(replacement)};
    return publish({&update, 1});
}

bool NavigationDynamicOcclusion::updateShape(NavigationShape shape,
                                             NavigationTransform transform,
                                             std::size_t maximumVoxelTests) {
    auto voxels = rasterize(shape, transform, maximumVoxelTests);
    if (!voxels)
        return false;
    Replacement update{this, std::move(*voxels)};
    return publish({&update, 1});
}

std::optional<OcclusionVoxelSet> NavigationDynamicOcclusion::rasterize(
    NavigationShape shape, NavigationTransform transform, std::size_t maximumVoxelTests) const {
    if (!volume_ || !shape.valid() || !transform.valid() || maximumVoxelTests == 0)
        return std::nullopt;
    const float radius = shape.boundingRadius();
    const Aabb affected{{transform.translation.x - radius,
                         transform.translation.y - radius,
                         transform.translation.z - radius},
                        {transform.translation.x + radius,
                         transform.translation.y + radius,
                         transform.translation.z + radius}};
    if (!affected.valid())
        return std::nullopt;
    // Grid coordinates are anchored to the power-of-two navigation bounds,
    // which may be substantially larger than the requested volume on its
    // shorter axes. Using volumeBounds() here selects unrelated cells in
    // anisotropic volumes and can silently rasterize an empty obstacle.
    const Aabb& bounds = volume_->navigationBounds();
    const float voxel = volume_->voxelSize();
    const Int3 dimensions = volume_->dimensions();
    auto coordinate = [&](float value, float minimum, std::int32_t count) {
        const double grid = (static_cast<double>(value) - static_cast<double>(minimum))
                            / static_cast<double>(voxel);
        return static_cast<std::int32_t>(
            std::floor(std::clamp(grid, 0.0, static_cast<double>(count - 1))));
    };
    const Int3 minimum{coordinate(affected.min.x, bounds.min.x, dimensions.x),
                       coordinate(affected.min.y, bounds.min.y, dimensions.y),
                       coordinate(affected.min.z, bounds.min.z, dimensions.z)};
    const Int3 maximum{coordinate(affected.max.x, bounds.min.x, dimensions.x),
                       coordinate(affected.max.y, bounds.min.y, dimensions.y),
                       coordinate(affected.max.z, bounds.min.z, dimensions.z)};
    const std::size_t tests = static_cast<std::size_t>(maximum.x - minimum.x + 1)
                              * static_cast<std::size_t>(maximum.y - minimum.y + 1)
                              * static_cast<std::size_t>(maximum.z - minimum.z + 1);
    if (tests > maximumVoxelTests)
        return std::nullopt;
    OcclusionVoxelSet occupied(removal_->voxels.get_allocator());
    occupied.reserve(tests);
    for (std::int32_t z = minimum.z; z <= maximum.z; ++z)
        for (std::int32_t y = minimum.y; y <= maximum.y; ++y)
            for (std::int32_t x = minimum.x; x <= maximum.x; ++x) {
                const Int3 cell{x, y, z};
                const Vec3 local = transform.inverseTransformPoint(volume_->voxelCenter(cell));
                bool inside{};
                if (shape.type == NavigationShapeType::sphere)
                    inside = local.lengthSquared() <= shape.radius * shape.radius;
                else if (shape.type == NavigationShapeType::capsule) {
                    const Vec3 axis = shape.up.normalized();
                    const float axial =
                        std::clamp(dot(local, axis), -shape.halfHeight, shape.halfHeight);
                    inside = (local - axis * axial).lengthSquared() <= shape.radius * shape.radius;
                } else {
                    const Vec3 forward = shape.forward.normalized();
                    const Vec3 up = shape.up.normalized();
                    const Vec3 right = cross(up, forward).normalized();
                    inside = std::abs(dot(local, forward)) <= shape.halfExtents.x
                             && std::abs(dot(local, right)) <= shape.halfExtents.y
                             && std::abs(dot(local, up)) <= shape.halfExtents.z;
                }
                if (inside)
                    occupied.insert(cell);
            }
    return occupied;
}

bool NavigationDynamicOcclusion::clear() noexcept {
    if (!volume_ || removal_->voxels.empty())
        return true;
    try {
        Replacement update(this);
        return publish({&update, 1});
    } catch (...) {
        return false;
    }
}

} // namespace beyond_the_stars
