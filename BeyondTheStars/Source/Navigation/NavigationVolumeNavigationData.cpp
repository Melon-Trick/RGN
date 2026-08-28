#include <BeyondTheStars/Navigation/NavigationVolumeNavigationData.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace beyond_the_stars {
namespace {

std::optional<Int3> partitionCounts(const Aabb& bounds, const NavigationSettings& settings) {
    if (!bounds.valid() || !settings.valid()) return std::nullopt;
    if (!settings.enableAutomaticVolumePartitioning) return Int3{1, 1, 1};
    const Vec3 size = bounds.size();
    const auto count = [&](float length) -> std::optional<std::int32_t> {
        const double value = std::ceil(static_cast<double>(length) /
                                       static_cast<double>(settings.maximumVolumePartitionSize));
        if (!std::isfinite(value) || value < 1.0 ||
            value > static_cast<double>(settings.maximumSubVolumesPerAxis)) return std::nullopt;
        return static_cast<std::int32_t>(value);
    };
    const auto x = count(size.x);
    const auto y = count(size.y);
    const auto z = count(size.z);
    if (!x || !y || !z) return std::nullopt;
    return Int3{*x, *y, *z};
}

} // namespace

NavigationVolumeNavigationData::NavigationVolumeNavigationData(
    std::shared_ptr<Volume> volume, NavigationVolumeNavigationDataSettings settings)
    : volume_(std::move(volume)), settings_(std::move(settings)) {}

std::optional<NavigationVolumeNavigationData> NavigationVolumeNavigationData::generate(
    Aabb bounds, const GeometryProvider& geometry,
    NavigationVolumeNavigationDataSettings settings) {
    BuildResult result = NavigationDataGenerator{}.generate(bounds, geometry, settings.generation);
    if (!result) return std::nullopt;
    return NavigationVolumeNavigationData{std::move(result.volume), std::move(settings)};
}

PartitionedGenerationResult NavigationVolumeNavigationData::generatePartitions(
    Aabb bounds, const GeometryProvider& geometry, const NavigationSettings& settings) {
    const auto counts = partitionCounts(bounds, settings);
    if (!counts)
        return {{}, BuildError::invalidData,
                "invalid partition bounds/settings or maximumSubVolumesPerAxis exceeded"};
    const std::uint64_t total = static_cast<std::uint64_t>(counts->x) *
                                static_cast<std::uint64_t>(counts->y) *
                                static_cast<std::uint64_t>(counts->z);
    if (total > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()))
        return {{}, BuildError::gridTooLarge, "partition count exceeds addressable memory"};

    PartitionedGenerationResult result;
    result.volumes.reserve(static_cast<std::size_t>(total));
    const Vec3 size = bounds.size();
    const Vec3 step{size.x / static_cast<float>(counts->x),
                    size.y / static_cast<float>(counts->y),
                    size.z / static_cast<float>(counts->z)};
    std::int32_t index{};
    for (std::int32_t z = 0; z < counts->z; ++z) {
        for (std::int32_t y = 0; y < counts->y; ++y) {
            for (std::int32_t x = 0; x < counts->x; ++x) {
                const Vec3 minimum = bounds.min +
                    Vec3{step.x * static_cast<float>(x),
                         step.y * static_cast<float>(y),
                         step.z * static_cast<float>(z)};
                const Vec3 maximum{
                    x + 1 == counts->x ? bounds.max.x : minimum.x + step.x,
                    y + 1 == counts->y ? bounds.max.y : minimum.y + step.y,
                    z + 1 == counts->z ? bounds.max.z : minimum.z + step.z};
                NavigationVolumeNavigationDataSettings volumeSettings;
                volumeSettings.generation = settings.build;
                volumeSettings.debugLabel = "partition-" + std::to_string(index);
                volumeSettings.debugVolumeIndex = index++;
                BuildResult built = NavigationDataGenerator{}.generate(
                    {minimum, maximum}, geometry, volumeSettings.generation);
                if (!built) return {{}, built.error, std::move(built.message)};
                result.volumes.emplace_back(std::move(built.volume), std::move(volumeSettings));
            }
        }
    }
    return result;
}

const Aabb* NavigationVolumeNavigationData::volumeBounds() const noexcept {
    return volume_ ? &volume_->volumeBounds() : nullptr;
}

const Aabb* NavigationVolumeNavigationData::navigationBounds() const noexcept {
    return volume_ ? &volume_->navigationBounds() : nullptr;
}

Int3 NavigationVolumeNavigationData::voxelDimensions() const noexcept {
    return volume_ ? volume_->dimensions() : Int3{};
}

std::optional<Int3> NavigationVolumeNavigationData::voxelFromPosition(Vec3 position) const noexcept {
    return volume_ ? volume_->worldToVoxel(position) : std::nullopt;
}

Vec3 NavigationVolumeNavigationData::leafNodePosition(SpatialCode spatialCode) const noexcept {
    if (!volume_) return {};
    const Int3 coordinate = spatialDecode(spatialCode);
    return volume_->contains(coordinate) ? volume_->voxelCenter(coordinate) : Vec3{};
}

Vec3 NavigationVolumeNavigationData::nodePosition(
    std::uint8_t layer, SpatialCode spatialCode) const noexcept {
    if (!volume_ || layer >= 31) return {};
    const Int3 coordinate = spatialDecode(spatialCode);
    const std::uint32_t integerScale = std::uint32_t{1} << layer;
    const Int3 dimensions = volume_->dimensions();
    if (coordinate.x < 0 || coordinate.y < 0 || coordinate.z < 0 ||
        static_cast<std::uint64_t>(coordinate.x) * integerScale >=
            static_cast<std::uint64_t>(dimensions.x) ||
        static_cast<std::uint64_t>(coordinate.y) * integerScale >=
            static_cast<std::uint64_t>(dimensions.y) ||
        static_cast<std::uint64_t>(coordinate.z) * integerScale >=
            static_cast<std::uint64_t>(dimensions.z)) return {};
    const float scale = static_cast<float>(integerScale);
    const Vec3 offset{(static_cast<float>(coordinate.x) + 0.5F) * scale * volume_->voxelSize(),
                      (static_cast<float>(coordinate.y) + 0.5F) * scale * volume_->voxelSize(),
                      (static_cast<float>(coordinate.z) + 0.5F) * scale * volume_->voxelSize()};
    return volume_->navigationBounds().min + offset;
}

std::optional<Int3> NavigationVolumeNavigationData::findNearestNavigableNode(
    Vec3 position, float agentRadius, std::size_t maximumVisited) const {
    return volume_ ? volume_->closestFree(position, agentRadius, maximumVisited) : std::nullopt;
}

std::vector<Int3> NavigationVolumeNavigationData::nodeNeighbours(
    Int3 coordinate, int connectivity, float agentRadius) const {
    return volume_ ? volume_->freeNeighbours(coordinate, connectivity, agentRadius)
                   : std::vector<Int3>{};
}

float NavigationVolumeNavigationData::layerRatio(std::uint8_t layer) const noexcept {
    return layer < 31 ? static_cast<float>(std::uint32_t{1} << layer) : 0.0F;
}

float NavigationVolumeNavigationData::layerInverseRatio(std::uint8_t layer) const noexcept {
    const float ratio = layerRatio(layer);
    return ratio > 0.0F ? 1.0F / ratio : 0.0F;
}

float NavigationVolumeNavigationData::layerNodeSize(std::uint8_t layer) const noexcept {
    return volume_ ? volume_->voxelSize() * layerRatio(layer) : 0.0F;
}

float NavigationVolumeNavigationData::layerNodeExtent(std::uint8_t layer) const noexcept {
    return layerNodeSize(layer) * 0.5F;
}

void NavigationVolumeNavigationData::reset() noexcept {
    volume_.reset();
    inNavigationDataChunk_ = false;
}

} // namespace beyond_the_stars
