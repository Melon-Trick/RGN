#include <beyond_the_stars/engine/world/navigation_modifier_system.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {

Aabb segmentBounds(Vec3 first, Vec3 second) noexcept {
    return {
        {std::min(first.x, second.x), std::min(first.y, second.y), std::min(first.z, second.z)},
        {std::max(first.x, second.x), std::max(first.y, second.y), std::max(first.z, second.z)}};
}

std::int32_t cellCoordinate(float value, float cellSize) noexcept {
    const double coordinate =
        std::floor(static_cast<double>(value) / static_cast<double>(cellSize));
    return static_cast<std::int32_t>(
        std::clamp(coordinate,
                   static_cast<double>(std::numeric_limits<std::int32_t>::min()),
                   static_cast<double>(std::numeric_limits<std::int32_t>::max())));
}

Int3 cellFor(Vec3 position, float cellSize) noexcept {
    return {cellCoordinate(position.x, cellSize),
            cellCoordinate(position.y, cellSize),
            cellCoordinate(position.z, cellSize)};
}

} // namespace

bool NavigationModifierVolume::valid() const noexcept {
    return bounds.valid() && std::isfinite(costMultiplier) && costMultiplier >= 1.0F
           && costMultiplier <= 15.0F;
}

NavigationModifierSnapshot::NavigationModifierSnapshot(
    std::uint64_t revision, std::vector<NavigationModifierVolume> volumes)
    : revision_(revision), volumes_(std::move(volumes)) {
    if (volumes_.empty())
        return;
    Aabb aggregate = volumes_.front().bounds;
    for (const auto& volume : volumes_) {
        aggregate = aggregate.merged(volume.bounds);
    }
    const Vec3 extent = aggregate.max - aggregate.min;
    const float longestAxis = std::max({extent.x, extent.y, extent.z});
    spatialCellSize_ = std::max(
        1.0F, longestAxis / std::max(1.0F, std::cbrt(static_cast<float>(volumes_.size()))));
    constexpr std::uint64_t maximumCellsPerVolume = 4'096;
    for (std::size_t index = 0; index < volumes_.size(); ++index) {
        if (!volumes_[index].enabled)
            continue;
        const Int3 first = cellFor(volumes_[index].bounds.min, spatialCellSize_);
        const Int3 last = cellFor(volumes_[index].bounds.max, spatialCellSize_);
        const auto xCount =
            static_cast<std::uint64_t>(static_cast<std::int64_t>(last.x) - first.x + 1);
        const auto yCount =
            static_cast<std::uint64_t>(static_cast<std::int64_t>(last.y) - first.y + 1);
        const auto zCount =
            static_cast<std::uint64_t>(static_cast<std::int64_t>(last.z) - first.z + 1);
        if (xCount > maximumCellsPerVolume || yCount > maximumCellsPerVolume
            || zCount > maximumCellsPerVolume || xCount * yCount > maximumCellsPerVolume
            || xCount * yCount * zCount > maximumCellsPerVolume) {
            globalVolumes_.push_back(index);
            continue;
        }
        for (std::int64_t z = first.z; z <= last.z; ++z)
            for (std::int64_t y = first.y; y <= last.y; ++y)
                for (std::int64_t x = first.x; x <= last.x; ++x)
                    spatialIndex_[{static_cast<std::int32_t>(x),
                                   static_cast<std::int32_t>(y),
                                   static_cast<std::int32_t>(z)}]
                        .push_back(index);
    }
}

NavigationUsageFlags NavigationModifierSnapshot::usageAt(Vec3 position) const noexcept {
    NavigationUsageFlags result{};
    const auto apply = [&](std::size_t index) {
        const auto& volume = volumes_[index];
        if (volume.enabled && volume.bounds.contains(position))
            result |= volume.usageFlags;
    };
    if (const auto found = spatialIndex_.find(cellFor(position, spatialCellSize_));
        found != spatialIndex_.end())
        for (const std::size_t index : found->second)
            apply(index);
    for (const std::size_t index : globalVolumes_)
        apply(index);
    return result;
}

float NavigationModifierSnapshot::costMultiplierAt(Vec3 position) const noexcept {
    float result = 1.0F;
    const auto apply = [&](std::size_t index) {
        const auto& volume = volumes_[index];
        if (volume.enabled && volume.bounds.contains(position))
            result = std::max(result, volume.costMultiplier);
    };
    if (const auto found = spatialIndex_.find(cellFor(position, spatialCellSize_));
        found != spatialIndex_.end())
        for (const std::size_t index : found->second)
            apply(index);
    for (const std::size_t index : globalVolumes_)
        apply(index);
    return result;
}

NavigationModifierQueryFilter::NavigationModifierQueryFilter(
    std::shared_ptr<const NavigationModifierSnapshot> snapshot, NavigationUsagePolicy policy)
    : snapshot_(std::move(snapshot)), policy_(policy) {}

bool NavigationModifierQueryFilter::valid() const noexcept {
    return snapshot_ && policy_.valid();
}

bool NavigationModifierQueryFilter::allow(const Volume& volume, Int3 from, Int3 to) const noexcept {
    static_cast<void>(from);
    if (!valid() || !volume.contains(to))
        return false;
    return allowAt(volume.voxelCenter(to));
}

bool NavigationModifierQueryFilter::allowAt(Vec3 position) const noexcept {
    if (!valid() || !position.finite())
        return false;
    const NavigationUsageFlags present = snapshot_->usageAt(position);
    return (present & policy_.blocked) == 0 && (present & ~policy_.allowed) == 0
           && (present & policy_.required) == policy_.required;
}

float NavigationModifierQueryFilter::costMultiplier(const Volume& volume,
                                                    Int3 from,
                                                    Int3 to) const noexcept {
    static_cast<void>(from);
    return valid() && volume.contains(to) ? snapshot_->costMultiplierAt(volume.voxelCenter(to))
                                          : std::numeric_limits<float>::infinity();
}

QueryPolicyOperations NavigationModifierQueryFilter::operations() const noexcept {
    return queryPolicyOperation(QueryPolicyOperation::filter)
           | queryPolicyOperation(QueryPolicyOperation::traversalCost);
}
float NavigationModifierQueryFilter::evaluate(const QueryPolicyContext& context) const {
    if (context.operation == QueryPolicyOperation::filter)
        return allowAt(context.to) ? context.defaultValue : 0.F;
    if (!valid() || !context.to.finite())
        return std::numeric_limits<float>::quiet_NaN();
    return context.operation == QueryPolicyOperation::traversalCost
               ? context.defaultValue * snapshot_->costMultiplierAt(context.to)
               : context.defaultValue;
}

NavigationModifierSystem::NavigationModifierSystem(std::size_t maximumChangeHistory)
    : maximumChangeHistory_(maximumChangeHistory) {}

std::optional<NavigationModifierId> NavigationModifierSystem::add(NavigationModifierVolume volume) {
    if (!volume.valid())
        return std::nullopt;
    std::unique_lock lock(mutex_);
    if (nextId_ == std::numeric_limits<NavigationModifierId>::max())
        return std::nullopt;
    volume.id = nextId_++;
    volumes_.push_back(volume);
    recordChange(volume.bounds);
    return volume.id;
}

bool NavigationModifierSystem::update(NavigationModifierVolume volume) {
    if (volume.id == 0 || !volume.valid())
        return false;
    std::unique_lock lock(mutex_);
    const auto found = std::find_if(volumes_.begin(), volumes_.end(), [&](const auto& current) {
        return current.id == volume.id;
    });
    if (found == volumes_.end())
        return false;
    const Aabb previousBounds = found->bounds;
    *found = volume;
    recordChange(previousBounds);
    if (!(previousBounds.min == volume.bounds.min && previousBounds.max == volume.bounds.max))
        recordChange(volume.bounds);
    return true;
}

bool NavigationModifierSystem::remove(NavigationModifierId id) {
    std::unique_lock lock(mutex_);
    const auto found = std::find_if(
        volumes_.begin(), volumes_.end(), [&](const auto& current) { return current.id == id; });
    if (found == volumes_.end())
        return false;
    const Aabb bounds = found->bounds;
    volumes_.erase(found);
    recordChange(bounds);
    return true;
}

void NavigationModifierSystem::clear() {
    std::unique_lock lock(mutex_);
    for (const auto& volume : volumes_)
        recordChange(volume.bounds);
    volumes_.clear();
}

std::optional<NavigationModifierVolume>
NavigationModifierSystem::modifier(NavigationModifierId id) const {
    std::shared_lock lock(mutex_);
    const auto found = std::find_if(
        volumes_.begin(), volumes_.end(), [&](const auto& current) { return current.id == id; });
    return found == volumes_.end() ? std::nullopt : std::optional<NavigationModifierVolume>{*found};
}

std::vector<NavigationModifierVolume> NavigationModifierSystem::modifiers() const {
    std::shared_lock lock(mutex_);
    return volumes_;
}

std::shared_ptr<const NavigationModifierSnapshot> NavigationModifierSystem::snapshot() const {
    std::shared_lock lock(mutex_);
    return std::shared_ptr<const NavigationModifierSnapshot>(
        new NavigationModifierSnapshot(revision_, volumes_));
}

std::uint64_t NavigationModifierSystem::revision() const noexcept {
    std::shared_lock lock(mutex_);
    return revision_;
}

bool NavigationModifierSystem::pathAffected(const Path& path, std::uint64_t sinceRevision) const {
    if (path.points.empty())
        return false;
    std::shared_lock lock(mutex_);
    if (sinceRevision >= revision_)
        return false;
    if (changes_.empty() || sinceRevision < changes_.front().revision)
        return true;
    for (const auto& change : changes_) {
        if (change.revision <= sinceRevision)
            continue;
        if (path.points.size() == 1 && change.bounds.contains(path.points.front().position))
            return true;
        for (std::size_t index = 1; index < path.points.size(); ++index)
            if (change.bounds.intersects(
                    segmentBounds(path.points[index - 1].position, path.points[index].position)))
                return true;
    }
    return false;
}

void NavigationModifierSystem::recordChange(Aabb bounds) {
    ++revision_;
    if (maximumChangeHistory_ == 0) {
        changes_.clear();
        return;
    }
    changes_.push_back({revision_, bounds});
    if (changes_.size() > maximumChangeHistory_)
        changes_.erase(changes_.begin(),
                       changes_.begin()
                           + static_cast<std::ptrdiff_t>(changes_.size() - maximumChangeHistory_));
}

} // namespace beyond_the_stars
