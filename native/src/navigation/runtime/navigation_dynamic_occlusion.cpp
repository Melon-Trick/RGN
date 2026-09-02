#include <beyond_the_stars/navigation/foundation/navigation_shape.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/runtime/navigation_dynamic_occlusion.h>
#include <beyond_the_stars/navigation/volume/volume.h>
#include <beyond_the_stars/navigation/volume/volume_mutation.h>
// NOLINTNEXTLINE(misc-include-cleaner): completes the private Volume::State used below.
#include <beyond_the_stars/navigation/volume/volume_state.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <unordered_set>
#include <utility>
#include <vector>

namespace beyond_the_stars {

NavigationDynamicOcclusion::NavigationDynamicOcclusion(std::shared_ptr<Volume> volume)
    : volume_(std::move(volume)) {}

NavigationDynamicOcclusion::~NavigationDynamicOcclusion() {
    static_cast<void>(clear());
}

NavigationDynamicOcclusion::NavigationDynamicOcclusion(NavigationDynamicOcclusion&& other) noexcept
    : volume_(std::move(other.volume_)), voxels_(std::move(other.voxels_)) {
    other.voxels_.clear();
}

NavigationDynamicOcclusion&
NavigationDynamicOcclusion::operator=(NavigationDynamicOcclusion&& other) noexcept {
    if (this == &other)
        return *this;
    static_cast<void>(clear());
    volume_ = std::move(other.volume_);
    voxels_ = std::move(other.voxels_);
    other.voxels_.clear();
    return *this;
}

bool NavigationDynamicOcclusion::update(const std::vector<Int3>& occupiedVoxels) {
    if (!volume_)
        return false;
    std::unordered_set<Int3, Int3Hash> replacement;
    replacement.reserve(occupiedVoxels.size());
    for (const Int3 coordinate : occupiedVoxels) {
        if (!volume_->contains(coordinate))
            return false;
        replacement.insert(coordinate);
    }
    if (!volume_->replaceDynamicOcclusion(voxels_, replacement))
        return false;
    voxels_ = std::move(replacement);
    return true;
}

bool NavigationDynamicOcclusion::updateShape(NavigationShape shape,
                                             NavigationTransform transform,
                                             std::size_t maximumVoxelTests) {
    if (!volume_ || !shape.valid() || !transform.valid() || maximumVoxelTests == 0)
        return false;
    const float radius = shape.boundingRadius();
    const Aabb affected{{transform.translation.x - radius,
                         transform.translation.y - radius,
                         transform.translation.z - radius},
                        {transform.translation.x + radius,
                         transform.translation.y + radius,
                         transform.translation.z + radius}};
    // Grid coordinates are anchored to the power-of-two navigation bounds,
    // which may be substantially larger than the requested volume on its
    // shorter axes. Using volumeBounds() here selects unrelated cells in
    // anisotropic volumes and can silently rasterize an empty obstacle.
    const Aabb& bounds = volume_->navigationBounds();
    const float voxel = volume_->voxelSize();
    const Int3 dimensions = volume_->dimensions();
    auto coordinate = [&](float value, float minimum, std::int32_t count) {
        return std::clamp(static_cast<std::int32_t>(std::floor((value - minimum) / voxel)),
                          std::int32_t{0},
                          count - 1);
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
        return false;
    std::vector<Int3> occupied;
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
                    occupied.push_back(cell);
            }
    return update(occupied);
}

bool NavigationDynamicOcclusion::clear() noexcept {
    if (!volume_ || voxels_.empty())
        return true;
    try {
        const std::unordered_set<Int3, Int3Hash> empty;
        if (!volume_->replaceDynamicOcclusion(voxels_, empty))
            return false;
        voxels_.clear();
        return true;
    } catch (...) {
        return false;
    }
}

bool Volume::replaceDynamicOcclusion(const std::unordered_set<Int3, Int3Hash>& previous,
                                     const std::unordered_set<Int3, Int3Hash>& replacement) {
    for (const Int3 coordinate : replacement)
        if (!contains(coordinate))
            return false;

    std::unique_lock lock(mutex_);
    for (const Int3 coordinate : previous) {
        if (replacement.contains(coordinate))
            continue;
        if (!state_->dynamicOcclusionCounts.contains(coordinate))
            return false;
    }
    detail::OccupancyDelta delta;
    for (const Int3 coordinate : previous) {
        if (replacement.contains(coordinate))
            continue;
        delta.dynamicChanges.push_back({coordinate, -1});
    }
    for (const Int3 coordinate : replacement) {
        if (previous.contains(coordinate))
            continue;
        delta.dynamicChanges.push_back({coordinate, 1});
    }
    if (delta.dynamicChanges.empty())
        return true;
    static_cast<void>(detail::VolumeMutation::apply(state_, dimensions_, delta));
    return true;
}

} // namespace beyond_the_stars
