#include <BeyondTheStars/Nav3D/Nav3DData.h>
#include <BeyondTheStars/Nav3D/TriBoxOverlap.h>

#include <morton.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <istream>
#include <limits>
#include <mutex>
#include <ostream>
#include <queue>

namespace beyond_the_stars {
namespace {
std::atomic<VolumeId> nextVolumeId{1};

std::int32_t nextPowerOfTwo(std::int32_t value) {
    std::uint32_t result = 1;
    while (result < static_cast<std::uint32_t>(value)) result <<= 1U;
    return static_cast<std::int32_t>(result);
}

std::int32_t clampIndex(float value, float origin, float voxelSize, std::int32_t maximum) {
    return std::clamp(static_cast<std::int32_t>(std::floor((value - origin) / voxelSize)), 0, maximum - 1);
}

void writeU32(std::ostream& output, std::uint32_t value) {
    const std::array<char,4> bytes{static_cast<char>(value), static_cast<char>(value >> 8U),
                                   static_cast<char>(value >> 16U), static_cast<char>(value >> 24U)};
    output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}
void writeU64(std::ostream& output, std::uint64_t value) {
    for (unsigned shift = 0; shift < 64; shift += 8) output.put(static_cast<char>(value >> shift));
}
void writeFloat(std::ostream& output, float value) { writeU32(output, std::bit_cast<std::uint32_t>(value)); }
bool readU32(std::istream& input, std::uint32_t& value) {
    std::array<unsigned char,4> bytes{};
    input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!input) return false;
    value = static_cast<std::uint32_t>(bytes[0]) | static_cast<std::uint32_t>(bytes[1]) << 8U |
            static_cast<std::uint32_t>(bytes[2]) << 16U | static_cast<std::uint32_t>(bytes[3]) << 24U;
    return true;
}
bool readU64(std::istream& input, std::uint64_t& value) {
    value = 0;
    for (unsigned shift = 0; shift < 64; shift += 8) {
        const int byte = input.get();
        if (byte == std::char_traits<char>::eof()) return false;
        value |= static_cast<std::uint64_t>(static_cast<unsigned char>(byte)) << shift;
    }
    return true;
}
bool readFloat(std::istream& input, float& value) {
    std::uint32_t bits{};
    if (!readU32(input, bits)) return false;
    value = std::bit_cast<float>(bits);
    return true;
}
} // namespace

MortonCode mortonEncode(Int3 coordinate) noexcept {
    return static_cast<MortonCode>(morton3D_64_encode(static_cast<std::uint_fast32_t>(coordinate.x),
                                                      static_cast<std::uint_fast32_t>(coordinate.y),
                                                      static_cast<std::uint_fast32_t>(coordinate.z)));
}
Int3 mortonDecode(MortonCode code) noexcept {
    std::uint_fast32_t x{};
    std::uint_fast32_t y{};
    std::uint_fast32_t z{};
    morton3D_64_decode(code, x, y, z);
    return {static_cast<std::int32_t>(x), static_cast<std::int32_t>(y), static_cast<std::int32_t>(z)};
}

void TriangleSoup::forEachTriangle(const std::function<void(const Triangle&)>& visitor) const {
    for (const auto& triangle : triangles_) visitor(triangle);
}

Volume::Volume(Aabb volumeBounds, Aabb navigationBounds, float voxelSize, Int3 dimensions)
    : id_(nextVolumeId.fetch_add(1)), volumeBounds_(volumeBounds), navigationBounds_(navigationBounds),
      voxelSize_(voxelSize), dimensions_(dimensions) {}

BuildResult Volume::create(Aabb bounds, BuildSettings settings) {
    if (!bounds.valid() || bounds.size().x <= 0.0F || bounds.size().y <= 0.0F || bounds.size().z <= 0.0F)
        return {{}, BuildError::invalidBounds, "volume bounds must be finite and non-empty"};
    if (!std::isfinite(settings.voxelSize) || settings.voxelSize <= 0.0F)
        return {{}, BuildError::invalidVoxelSize, "voxel size must be finite and positive"};
    if (!std::isfinite(settings.obstaclePadding) || settings.obstaclePadding < 0.0F)
        return {{}, BuildError::invalidData, "obstacle padding must be finite and non-negative"};
    const Vec3 size = bounds.size();
    const double requestedValue = std::ceil(static_cast<double>(std::max({size.x, size.y, size.z})) /
                                            static_cast<double>(settings.voxelSize));
    if (!std::isfinite(requestedValue) || requestedValue > 2'097'151.0)
        return {{}, BuildError::coordinateOverflow, "grid exceeds 21-bit Morton coordinates"};
    const auto requested = static_cast<std::int32_t>(requestedValue);
    const std::int32_t edge = std::max(4, nextPowerOfTwo(requested));
    if (edge <= 0 || edge > 2'097'151)
        return {{}, BuildError::coordinateOverflow, "grid exceeds 21-bit Morton coordinates"};
    const std::uint64_t count = static_cast<std::uint64_t>(edge) * static_cast<std::uint64_t>(edge) *
                                static_cast<std::uint64_t>(edge);
    if (count > settings.maximumVoxelCount)
        return {{}, BuildError::gridTooLarge, "grid exceeds explicit maximumVoxelCount budget"};
    const float navSize = static_cast<float>(edge) * settings.voxelSize;
    const Vec3 center = bounds.center();
    const Vec3 half{navSize * 0.5F, navSize * 0.5F, navSize * 0.5F};
    auto volume = std::shared_ptr<Volume>(new Volume(bounds, {center - half, center + half},
                                                     settings.voxelSize, {edge, edge, edge}));
    return {std::move(volume), BuildError::none, {}};
}

BuildResult Volume::empty(Aabb bounds, BuildSettings settings) { return create(bounds, settings); }

BuildResult Volume::build(Aabb bounds, const GeometryProvider& geometry, BuildSettings settings) {
    BuildResult result = create(bounds, settings);
    if (!result) return result;
    auto& volume = *result.volume;
    geometry.forEachTriangle([&](const Triangle& triangle) {
        if (!triangle.a.finite() || !triangle.b.finite() || !triangle.c.finite()) return;
        const Aabb triangleBounds = triangle.bounds().expanded(std::max(0.0F, settings.obstaclePadding));
        if (!triangleBounds.intersects(volume.navigationBounds_)) return;
        const Int3 first{
            clampIndex(triangleBounds.min.x, volume.navigationBounds_.min.x, volume.voxelSize_, volume.dimensions_.x),
            clampIndex(triangleBounds.min.y, volume.navigationBounds_.min.y, volume.voxelSize_, volume.dimensions_.y),
            clampIndex(triangleBounds.min.z, volume.navigationBounds_.min.z, volume.voxelSize_, volume.dimensions_.z)};
        const Int3 last{
            clampIndex(triangleBounds.max.x, volume.navigationBounds_.min.x, volume.voxelSize_, volume.dimensions_.x),
            clampIndex(triangleBounds.max.y, volume.navigationBounds_.min.y, volume.voxelSize_, volume.dimensions_.y),
            clampIndex(triangleBounds.max.z, volume.navigationBounds_.min.z, volume.voxelSize_, volume.dimensions_.z)};
        for (std::int32_t z = first.z; z <= last.z; ++z)
            for (std::int32_t y = first.y; y <= last.y; ++y)
                for (std::int32_t x = first.x; x <= last.x; ++x) {
                    const Int3 coordinate{x, y, z};
                    if (intersects(triangle, volume.voxelBounds(coordinate).expanded(settings.obstaclePadding)))
                        volume.occupied_.insert(coordinate);
                }
    });
    {
        std::unique_lock lock(volume.mutex_);
        volume.rebuildHierarchyLocked();
    }
    return result;
}

bool Volume::contains(Int3 coordinate) const noexcept {
    return coordinate.x >= 0 && coordinate.y >= 0 && coordinate.z >= 0 &&
           coordinate.x < dimensions_.x && coordinate.y < dimensions_.y && coordinate.z < dimensions_.z;
}

std::optional<Int3> Volume::worldToVoxel(Vec3 point) const noexcept {
    if (!navigationBounds_.contains(point)) return std::nullopt;
    const auto convert = [&](float value, float origin, std::int32_t maximum) {
        return std::clamp(static_cast<std::int32_t>(std::floor((value - origin) / voxelSize_)), 0, maximum - 1);
    };
    return Int3{convert(point.x, navigationBounds_.min.x, dimensions_.x),
                convert(point.y, navigationBounds_.min.y, dimensions_.y),
                convert(point.z, navigationBounds_.min.z, dimensions_.z)};
}

Vec3 Volume::voxelCenter(Int3 coordinate) const noexcept {
    return navigationBounds_.min + Vec3{(static_cast<float>(coordinate.x) + 0.5F) * voxelSize_,
                                        (static_cast<float>(coordinate.y) + 0.5F) * voxelSize_,
                                        (static_cast<float>(coordinate.z) + 0.5F) * voxelSize_};
}
Aabb Volume::voxelBounds(Int3 coordinate) const noexcept {
    const Vec3 minimum = navigationBounds_.min + Vec3{static_cast<float>(coordinate.x) * voxelSize_,
                                                       static_cast<float>(coordinate.y) * voxelSize_,
                                                       static_cast<float>(coordinate.z) * voxelSize_};
    const Vec3 delta{voxelSize_, voxelSize_, voxelSize_};
    return {minimum, minimum + delta};
}

bool Volume::occupied(Int3 coordinate) const {
    if (!contains(coordinate)) return true;
    std::shared_lock lock(mutex_);
    return occupied_.contains(coordinate);
}

bool Volume::traversableLocked(Int3 coordinate, float radius) const {
    if (!contains(coordinate)) return false;
    const Vec3 center = voxelCenter(coordinate);
    if (!volumeBounds_.contains(center)) return false;
    if (radius > 0.0F) {
        const Vec3 extent{radius, radius, radius};
        if (!volumeBounds_.contains(center - extent) || !volumeBounds_.contains(center + extent)) return false;
    }
    const std::int32_t cells = radius > 0.0F ? static_cast<std::int32_t>(std::ceil(radius / voxelSize_)) + 1 : 0;
    const float radiusSquared = radius * radius;
    for (std::int32_t z = -cells; z <= cells; ++z)
        for (std::int32_t y = -cells; y <= cells; ++y)
            for (std::int32_t x = -cells; x <= cells; ++x) {
                const Int3 sample = coordinate + Int3{x, y, z};
                if (!contains(sample) || !occupied_.contains(sample)) continue;
                if (radius <= 0.0F || distanceSquared(center, voxelBounds(sample).closestPoint(center)) <= radiusSquared)
                    return false;
            }
    return true;
}
bool Volume::traversable(Int3 coordinate, float radius) const {
    std::shared_lock lock(mutex_);
    return traversableLocked(coordinate, std::max(0.0F, radius));
}

std::vector<Int3> Volume::freeNeighbours(Int3 coordinate, int connectivity, float radius) const {
    connectivity = connectivity == 6 || connectivity == 18 ? connectivity : 26;
    std::vector<Int3> result;
    result.reserve(static_cast<std::size_t>(connectivity));
    std::shared_lock lock(mutex_);
    for (std::int32_t z = -1; z <= 1; ++z)
        for (std::int32_t y = -1; y <= 1; ++y)
            for (std::int32_t x = -1; x <= 1; ++x) {
                const int axes = (x != 0) + (y != 0) + (z != 0);
                if (axes == 0 || (connectivity == 6 && axes != 1) || (connectivity == 18 && axes == 3)) continue;
                const Int3 neighbour = coordinate + Int3{x, y, z};
                if (traversableLocked(neighbour, radius)) result.push_back(neighbour);
            }
    return result;
}

std::optional<Int3> Volume::closestFree(Vec3 point, float radius, std::size_t maximumVisited) const {
    auto origin = worldToVoxel(navigationBounds_.closestPoint(point));
    if (!origin) return std::nullopt;
    std::queue<Int3> pending;
    std::unordered_set<Int3, Int3Hash> visited;
    pending.push(*origin);
    visited.insert(*origin);
    constexpr std::array<Int3, 6> directions{{{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}}};
    while (!pending.empty() && visited.size() <= maximumVisited) {
        const Int3 current = pending.front(); pending.pop();
        if (traversable(current, radius)) return current;
        for (const Int3 direction : directions) {
            const Int3 next = current + direction;
            if (contains(next) && visited.insert(next).second) pending.push(next);
        }
    }
    return std::nullopt;
}

std::vector<Int3> Volume::occupiedVoxels() const {
    std::shared_lock lock(mutex_);
    return {occupied_.begin(), occupied_.end()};
}

std::uint64_t Volume::leafMask(Int3 leafCoordinate) const {
    if (leafCoordinate.x < 0 || leafCoordinate.y < 0 || leafCoordinate.z < 0) return 0;
    std::shared_lock lock(mutex_);
    const auto found = leafMasks_.find(mortonEncode(leafCoordinate));
    return found == leafMasks_.end() ? 0 : found->second;
}

bool Volume::setOccupied(Int3 coordinate, bool value) {
    if (!contains(coordinate)) return false;
    std::unique_lock lock(mutex_);
    const bool changed = value ? occupied_.insert(coordinate).second : occupied_.erase(coordinate) != 0;
    if (changed) { rebuildHierarchyLocked(); revision_.fetch_add(1); }
    return changed;
}

std::size_t Volume::setOccupied(const Aabb& area, bool value) {
    if (!area.valid() || !area.intersects(navigationBounds_)) return 0;
    const auto first = worldToVoxel(navigationBounds_.closestPoint(area.min));
    const auto last = worldToVoxel(navigationBounds_.closestPoint(area.max));
    if (!first || !last) return 0;
    std::size_t changed{};
    std::unique_lock lock(mutex_);
    for (std::int32_t z = first->z; z <= last->z; ++z)
        for (std::int32_t y = first->y; y <= last->y; ++y)
            for (std::int32_t x = first->x; x <= last->x; ++x) {
                const Int3 coordinate{x,y,z};
                if (!voxelBounds(coordinate).intersects(area)) continue;
                changed += value ? static_cast<std::size_t>(occupied_.insert(coordinate).second)
                                 : static_cast<std::size_t>(occupied_.erase(coordinate) != 0);
            }
    if (changed != 0) { rebuildHierarchyLocked(); revision_.fetch_add(1); }
    return changed;
}

void Volume::rebuildHierarchyLocked() {
    leafMasks_.clear();
    std::unordered_set<Int3, Int3Hash> current;
    for (const Int3 coordinate : occupied_) {
        const Int3 leaf{coordinate.x / 4, coordinate.y / 4, coordinate.z / 4};
        const auto bit = static_cast<unsigned>((coordinate.x & 3) + ((coordinate.y & 3) << 2) + ((coordinate.z & 3) << 4));
        leafMasks_[mortonEncode(leaf)] |= std::uint64_t{1} << bit;
        current.insert(leaf);
    }
    occupiedNodesPerLayer_.clear();
    while (!current.empty()) {
        occupiedNodesPerLayer_.push_back(current.size());
        if (current.size() == 1 && current.contains({0,0,0})) break;
        std::unordered_set<Int3, Int3Hash> parent;
        for (const Int3 node : current) parent.insert({node.x / 2, node.y / 2, node.z / 2});
        if (parent == current) break;
        current = std::move(parent);
    }
}

SvoStats Volume::stats() const {
    std::shared_lock lock(mutex_);
    return {dimensions_, static_cast<std::uint64_t>(dimensions_.x) * static_cast<std::uint64_t>(dimensions_.y) *
                         static_cast<std::uint64_t>(dimensions_.z), occupied_.size(), leafMasks_.size(),
            occupiedNodesPerLayer_, revision_.load()};
}

bool Volume::serialize(std::ostream& output) const {
    static_assert(sizeof(float) == sizeof(std::uint32_t));
    constexpr std::array<char,8> magic{'N','A','V','3','D','S','V','O'};
    std::shared_lock lock(mutex_);
    output.write(magic.data(), static_cast<std::streamsize>(magic.size()));
    writeU32(output, 1);
    for (const float value : {volumeBounds_.min.x, volumeBounds_.min.y, volumeBounds_.min.z,
                              volumeBounds_.max.x, volumeBounds_.max.y, volumeBounds_.max.z, voxelSize_})
        writeFloat(output, value);
    writeU64(output, static_cast<std::uint64_t>(occupied_.size()));
    std::vector<Int3> ordered(occupied_.begin(), occupied_.end());
    std::sort(ordered.begin(), ordered.end(), [](Int3 lhs, Int3 rhs) {
        if (lhs.z != rhs.z) return lhs.z < rhs.z;
        if (lhs.y != rhs.y) return lhs.y < rhs.y;
        return lhs.x < rhs.x;
    });
    for (const Int3 coordinate : ordered) {
        writeU32(output, static_cast<std::uint32_t>(coordinate.x));
        writeU32(output, static_cast<std::uint32_t>(coordinate.y));
        writeU32(output, static_cast<std::uint32_t>(coordinate.z));
    }
    return static_cast<bool>(output);
}

BuildResult Volume::deserialize(std::istream& input, const SerializationLimits& limits) {
    if (limits.maximumVoxelCount == 0 || limits.maximumOccupiedVoxelCount == 0)
        return {{}, BuildError::invalidData, "serialization limits must be non-zero"};
    constexpr std::array<char,8> expected{'N','A','V','3','D','S','V','O'};
    std::array<char,8> magic{};
    input.read(magic.data(), static_cast<std::streamsize>(magic.size()));
    std::uint32_t version{};
    if (!input || magic != expected || !readU32(input, version) || version != 1)
        return {{}, BuildError::invalidData, "invalid Nav3D SVO header"};
    std::array<float,7> values{};
    for (float& value : values) if (!readFloat(input, value)) return {{}, BuildError::ioFailure, "truncated Nav3D SVO header"};
    const Aabb bounds{{values[0],values[1],values[2]},{values[3],values[4],values[5]}};
    BuildResult result = create(bounds, {values[6], 0.0F, limits.maximumVoxelCount});
    if (!result) return result;
    std::uint64_t count{};
    if (!readU64(input, count)) return {{}, BuildError::ioFailure, "missing occupied voxel count"};
    const auto stats = result.volume->stats();
    if (count > limits.maximumOccupiedVoxelCount || count > stats.voxelCount)
        return {{}, BuildError::invalidData, "occupied voxel count exceeds configured limits"};
    {
        std::unique_lock lock(result.volume->mutex_);
        result.volume->occupied_.reserve(static_cast<std::size_t>(count));
        for (std::uint64_t index = 0; index < count; ++index) {
            std::uint32_t x{}, y{}, z{};
            if (!readU32(input, x) || !readU32(input, y) || !readU32(input, z))
                return {{}, BuildError::ioFailure, "truncated occupied voxel data"};
            if (x > static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max()) ||
                y > static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max()) ||
                z > static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max()))
                return {{}, BuildError::invalidData, "voxel coordinate overflow"};
            const Int3 coordinate{static_cast<std::int32_t>(x), static_cast<std::int32_t>(y), static_cast<std::int32_t>(z)};
            if (!result.volume->contains(coordinate) || !result.volume->occupied_.insert(coordinate).second)
                return {{}, BuildError::invalidData, "invalid or duplicate occupied voxel"};
        }
        result.volume->rebuildHierarchyLocked();
    }
    return result;
}

} // namespace beyond_the_stars
