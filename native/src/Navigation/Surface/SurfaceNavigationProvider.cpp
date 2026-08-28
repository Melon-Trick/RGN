#include <BeyondTheStars/Navigation/Surface/SurfaceNavigationProvider.h>

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPath.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <mutex>
#include <queue>
#include <shared_mutex>
#include <unordered_map>
#include <utility>

namespace beyond_the_stars {
namespace {

constexpr std::size_t invalidIndex = std::numeric_limits<std::size_t>::max();

struct CellKey {
    std::int64_t x{};
    std::int64_t y{};
    std::int64_t z{};
    constexpr bool operator==(const CellKey&) const noexcept = default;
};

struct EdgeKey {
    std::size_t first{};
    std::size_t second{};
    constexpr bool operator==(const EdgeKey&) const noexcept = default;
};

std::size_t mix(std::uint64_t value) noexcept {
    value ^= value >> 30U;
    value *= 0xbf58476d1ce4e5b9ULL;
    value ^= value >> 27U;
    value *= 0x94d049bb133111ebULL;
    return static_cast<std::size_t>(value ^ (value >> 31U));
}

struct CellKeyHash {
    std::size_t operator()(CellKey cell) const noexcept {
        return mix(static_cast<std::uint64_t>(cell.x)) ^
               (mix(static_cast<std::uint64_t>(cell.y)) << 1U) ^
               (mix(static_cast<std::uint64_t>(cell.z)) << 7U);
    }
};

struct EdgeKeyHash {
    std::size_t operator()(EdgeKey edge) const noexcept {
        return mix(edge.first) ^ (mix(edge.second) << 1U);
    }
};

struct Patch {
    SurfacePatchId id{};
    Triangle triangle{};
    Vec3 center{};
    Vec3 normal{};
    std::vector<std::size_t> neighbours;
    bool enabled{true};
};

struct SurfaceSnapshot {
    std::vector<Patch> patches;
    SurfaceBuildSettings settings{};
    std::uint64_t revision{};
};

struct Projection {
    std::size_t patch{invalidIndex};
    Vec3 point{};
    float distanceSquared{std::numeric_limits<float>::infinity()};
};

Vec3 closestPointOnTriangle(Vec3 point, const Triangle& triangle) noexcept {
    const Vec3 ab = triangle.b - triangle.a;
    const Vec3 ac = triangle.c - triangle.a;
    const Vec3 ap = point - triangle.a;
    const float d1 = dot(ab, ap);
    const float d2 = dot(ac, ap);
    if (d1 <= 0.0F && d2 <= 0.0F) return triangle.a;

    const Vec3 bp = point - triangle.b;
    const float d3 = dot(ab, bp);
    const float d4 = dot(ac, bp);
    if (d3 >= 0.0F && d4 <= d3) return triangle.b;

    const float vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0F && d1 >= 0.0F && d3 <= 0.0F)
        return triangle.a + ab * (d1 / (d1 - d3));

    const Vec3 cp = point - triangle.c;
    const float d5 = dot(ab, cp);
    const float d6 = dot(ac, cp);
    if (d6 >= 0.0F && d5 <= d6) return triangle.c;

    const float vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0F && d2 >= 0.0F && d6 <= 0.0F)
        return triangle.a + ac * (d2 / (d2 - d6));

    const float va = d3 * d6 - d5 * d4;
    if (va <= 0.0F && d4 - d3 >= 0.0F && d5 - d6 >= 0.0F) {
        const Vec3 bc = triangle.c - triangle.b;
        return triangle.b + bc * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));
    }

    const float denominator = 1.0F / (va + vb + vc);
    return triangle.a + ab * (vb * denominator) + ac * (vc * denominator);
}

std::optional<CellKey> cellFor(Vec3 point, float tolerance) noexcept {
    constexpr double limit = static_cast<double>(
        std::numeric_limits<std::int64_t>::max() / 2);
    const std::array<double, 3> scaled{
        static_cast<double>(point.x) / tolerance,
        static_cast<double>(point.y) / tolerance,
        static_cast<double>(point.z) / tolerance};
    if (!std::isfinite(scaled[0]) || !std::isfinite(scaled[1]) ||
        !std::isfinite(scaled[2]) || std::abs(scaled[0]) > limit ||
        std::abs(scaled[1]) > limit || std::abs(scaled[2]) > limit)
        return std::nullopt;
    return CellKey{
        static_cast<std::int64_t>(std::floor(scaled[0])),
        static_cast<std::int64_t>(std::floor(scaled[1])),
        static_cast<std::int64_t>(std::floor(scaled[2]))};
}

class VertexWelder final {
public:
    explicit VertexWelder(float tolerance) noexcept
        : tolerance_(tolerance), toleranceSquared_(tolerance * tolerance) {}

    [[nodiscard]] std::optional<std::size_t> add(Vec3 point) {
        const auto cell = cellFor(point, tolerance_);
        if (!cell) return std::nullopt;
        for (std::int64_t x = -1; x <= 1; ++x) {
            for (std::int64_t y = -1; y <= 1; ++y) {
                for (std::int64_t z = -1; z <= 1; ++z) {
                    const CellKey neighbour{
                        cell->x + x, cell->y + y, cell->z + z};
                    const auto bucket = cells_.find(neighbour);
                    if (bucket == cells_.end()) continue;
                    for (const std::size_t vertex : bucket->second)
                        if (distanceSquared(vertices_[vertex], point) <=
                            toleranceSquared_)
                            return vertex;
                }
            }
        }
        const std::size_t id = vertices_.size();
        vertices_.push_back(point);
        cells_[*cell].push_back(id);
        return id;
    }

private:
    float tolerance_{};
    float toleranceSquared_{};
    std::vector<Vec3> vertices_;
    std::unordered_map<CellKey, std::vector<std::size_t>, CellKeyHash> cells_;
};

EdgeKey edgeKey(std::size_t first, std::size_t second) noexcept {
    if (second < first) std::swap(first, second);
    return {first, second};
}

float normalAngle(Vec3 first, Vec3 second) noexcept {
    return std::acos(std::clamp(dot(first, second), -1.0F, 1.0F));
}

Projection projectToSurface(
    Vec3 point, const std::vector<Patch>& patches,
    float maximumProjectionDistance) noexcept {
    Projection result;
    const float maximumDistanceSquared =
        maximumProjectionDistance * maximumProjectionDistance;
    for (std::size_t index = 0; index < patches.size(); ++index) {
        if (!patches[index].enabled) continue;
        const Vec3 projected = closestPointOnTriangle(point, patches[index].triangle);
        const float candidate = distanceSquared(point, projected);
        if (candidate <= maximumDistanceSquared &&
            candidate < result.distanceSquared) {
            result = {index, projected, candidate};
        }
    }
    return result;
}

void appendUnique(Path& path, Vec3 position) {
    if (path.points.empty() ||
        distanceSquared(path.points.back().position, position) > 1.0e-10F)
        path.points.push_back({position, 0, {}});
}

} // namespace

bool SurfaceBuildSettings::valid() const noexcept {
    return std::isfinite(maximumProjectionDistance) &&
           maximumProjectionDistance >= 0.0F &&
           std::isfinite(edgeWeldTolerance) && edgeWeldTolerance > 0.0F &&
           std::isfinite(maximumNormalAngleDegrees) &&
           maximumNormalAngleDegrees >= 0.0F &&
           maximumNormalAngleDegrees <= 180.0F &&
           std::isfinite(normalChangeCost) && normalChangeCost >= 0.0F &&
           maximumTriangles > 0 && maximumEdges > 0;
}

struct SurfaceNavigationProvider::Implementation {
    mutable std::shared_mutex mutex;
    std::vector<Patch> patches;
    SurfaceBuildSettings settings{};
    Aabb bounds{};
    std::size_t edgeCount{};
    std::uint64_t revision{1};
};

SurfaceNavigationProvider::SurfaceNavigationProvider()
    : implementation_(std::make_unique<Implementation>()) {}
SurfaceNavigationProvider::~SurfaceNavigationProvider() = default;
SurfaceNavigationProvider::SurfaceNavigationProvider(
    SurfaceNavigationProvider&&) noexcept = default;
SurfaceNavigationProvider& SurfaceNavigationProvider::operator=(
    SurfaceNavigationProvider&&) noexcept = default;

SurfaceBuildResult SurfaceNavigationProvider::build(
    const GeometryProvider& geometry, const SurfaceBuildSettings& settings) {
    if (!implementation_) implementation_ = std::make_unique<Implementation>();
    if (!settings.valid())
        return {SurfaceBuildStatus::invalidInput, 0, 0,
                "invalid surface build settings"};

    std::vector<Patch> patches;
    bool exceeded{};
    bool invalid{};
    geometry.forEachTriangle([&](const Triangle& triangle) {
        if (exceeded || invalid) return;
        if (patches.size() >= settings.maximumTriangles) {
            exceeded = true;
            return;
        }
        if (!triangle.a.finite() || !triangle.b.finite() ||
            !triangle.c.finite()) {
            invalid = true;
            return;
        }
        const Vec3 normal = triangle.normal();
        const Vec3 center = (triangle.a + triangle.b + triangle.c) / 3.0F;
        if (!normal.finite() || !center.finite() ||
            normal.lengthSquared() < 0.99F) {
            invalid = true;
            return;
        }
        patches.push_back({static_cast<SurfacePatchId>(patches.size() + 1U),
                           triangle, center, normal, {}, true});
    });
    if (exceeded)
        return {SurfaceBuildStatus::budgetExceeded, patches.size(), 0,
                "surface triangle budget exceeded"};
    if (invalid || patches.empty())
        return {SurfaceBuildStatus::invalidInput, patches.size(), 0,
                invalid ? "surface geometry contains an invalid triangle"
                        : "surface geometry is empty"};

    std::unordered_map<EdgeKey, std::vector<std::size_t>, EdgeKeyHash> edges;
    edges.reserve(patches.size() * 3U);
    VertexWelder welder(settings.edgeWeldTolerance);
    for (std::size_t index = 0; index < patches.size(); ++index) {
        const Triangle& triangle = patches[index].triangle;
        for (const auto& [first, second] :
             {std::pair{triangle.a, triangle.b},
              std::pair{triangle.b, triangle.c},
              std::pair{triangle.c, triangle.a}}) {
            const auto firstVertex = welder.add(first);
            const auto secondVertex = welder.add(second);
            if (!firstVertex || !secondVertex)
                return {SurfaceBuildStatus::invalidInput, patches.size(), 0,
                        "surface coordinates exceed weld quantization range"};
            if (*firstVertex == *secondVertex)
                return {SurfaceBuildStatus::invalidInput, patches.size(), 0,
                        "surface edge collapses within weld tolerance"};
            edges[edgeKey(*firstVertex, *secondVertex)].push_back(index);
        }
    }

    const float maximumAngleRadians =
        settings.maximumNormalAngleDegrees *
        (3.14159265358979323846F / 180.0F);
    std::size_t edgeCount{};
    for (const auto& [key, owners] : edges) {
        static_cast<void>(key);
        for (std::size_t first = 0; first < owners.size(); ++first) {
            for (std::size_t second = first + 1; second < owners.size(); ++second) {
                const std::size_t a = owners[first];
                const std::size_t b = owners[second];
                if (a == b || normalAngle(patches[a].normal, patches[b].normal) >
                                  maximumAngleRadians + 1.0e-6F)
                    continue;
                if (edgeCount >= settings.maximumEdges)
                    return {SurfaceBuildStatus::budgetExceeded, patches.size(),
                            edgeCount, "surface edge budget exceeded"};
                patches[a].neighbours.push_back(b);
                patches[b].neighbours.push_back(a);
                ++edgeCount;
            }
        }
    }

    Aabb bounds = patches.front().triangle.bounds();
    for (const Patch& patch : patches) {
        const Aabb patchBounds = patch.triangle.bounds();
        bounds.min = {std::min(bounds.min.x, patchBounds.min.x),
                      std::min(bounds.min.y, patchBounds.min.y),
                      std::min(bounds.min.z, patchBounds.min.z)};
        bounds.max = {std::max(bounds.max.x, patchBounds.max.x),
                      std::max(bounds.max.y, patchBounds.max.y),
                      std::max(bounds.max.z, patchBounds.max.z)};
    }

    std::unique_lock lock(implementation_->mutex);
    implementation_->patches = std::move(patches);
    implementation_->settings = settings;
    implementation_->bounds = bounds.expanded(settings.maximumProjectionDistance);
    implementation_->edgeCount = edgeCount;
    ++implementation_->revision;
    return {SurfaceBuildStatus::success, implementation_->patches.size(),
            edgeCount, {}};
}

bool SurfaceNavigationProvider::valid() const noexcept {
    if (!implementation_) return false;
    std::shared_lock lock(implementation_->mutex);
    return !implementation_->patches.empty() && implementation_->bounds.valid();
}

Aabb SurfaceNavigationProvider::bounds() const noexcept {
    if (!implementation_) return {};
    std::shared_lock lock(implementation_->mutex);
    return implementation_->bounds;
}

PathResult SurfaceNavigationProvider::findPath(
    Vec3 start, Vec3 goal, const QueryOptions& options) const {
    if (!implementation_ || !start.finite() || !goal.finite() ||
        options.search.maximumExpandedNodes == 0 ||
        !std::isfinite(options.search.heuristicWeight) || options.search.heuristicWeight < 0.0F ||
        !std::isfinite(options.traversal.fixedTraversalCost) ||
        options.traversal.fixedTraversalCost < 0.0F ||
        !std::isfinite(options.traversal.agentRadius) || options.traversal.agentRadius != 0.0F ||
        options.policies.queryFilter || options.policies.traversalCostCalculator)
        return {PathStatus::invalidRequest, {}, "invalid surface path request"};

    SurfaceSnapshot snapshot;
    {
        std::shared_lock lock(implementation_->mutex);
        if (implementation_->patches.empty())
            return {PathStatus::invalidRequest, {},
                    "surface provider has not been built"};
        snapshot = {implementation_->patches, implementation_->settings,
                    implementation_->revision};
    }
    const Projection projectedStart = projectToSurface(
        start, snapshot.patches, snapshot.settings.maximumProjectionDistance);
    const Projection projectedGoal = projectToSurface(
        goal, snapshot.patches, snapshot.settings.maximumProjectionDistance);
    if (projectedStart.patch == invalidIndex || projectedGoal.patch == invalidIndex)
        return {PathStatus::noPath, {},
                "start or goal is outside the surface projection range"};

    struct Record {
        float cost{std::numeric_limits<float>::infinity()};
        std::size_t parent{invalidIndex};
        bool closed{};
    };
    struct QueueEntry {
        float score{};
        std::size_t patch{};
    };
    struct QueueGreater {
        bool operator()(const QueueEntry& first,
                        const QueueEntry& second) const noexcept {
            return first.score > second.score;
        }
    };

    std::vector<Record> records(snapshot.patches.size());
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, QueueGreater> pending;
    records[projectedStart.patch].cost = 0.0F;
    pending.push({0.0F, projectedStart.patch});
    std::size_t expanded{};
    bool reached{};
    while (!pending.empty() && expanded < options.search.maximumExpandedNodes) {
        const QueueEntry current = pending.top();
        pending.pop();
        Record& currentRecord = records[current.patch];
        if (currentRecord.closed) continue;
        currentRecord.closed = true;
        ++expanded;
        if (current.patch == projectedGoal.patch) {
            reached = true;
            break;
        }
        const Patch& currentPatch = snapshot.patches[current.patch];
        for (const std::size_t neighbour : currentPatch.neighbours) {
            const Patch& next = snapshot.patches[neighbour];
            Record& nextRecord = records[neighbour];
            if (!next.enabled || nextRecord.closed) continue;
            const float candidate =
                currentRecord.cost + distance(currentPatch.center, next.center) +
                snapshot.settings.normalChangeCost *
                    normalAngle(currentPatch.normal, next.normal) +
                options.traversal.fixedTraversalCost;
            if (candidate + 1.0e-6F >= nextRecord.cost) continue;
            nextRecord.cost = candidate;
            nextRecord.parent = current.patch;
            const float heuristic = distance(next.center, projectedGoal.point);
            pending.push({candidate + options.search.heuristicWeight * heuristic,
                          neighbour});
        }
    }
    if (!reached)
        return {pending.empty() ? PathStatus::noPath : PathStatus::budgetExceeded,
                {}, pending.empty() ? "no connected surface route"
                                    : "surface expansion budget exhausted"};

    std::vector<std::size_t> chain;
    for (std::size_t patch = projectedGoal.patch; patch != invalidIndex;
         patch = records[patch].parent)
        chain.push_back(patch);
    std::reverse(chain.begin(), chain.end());

    Path path;
    path.expandedNodes = expanded;
    path.volumeRevision = snapshot.revision;
    appendUnique(path, projectedStart.point);
    for (const std::size_t patch : chain)
        appendUnique(path, snapshot.patches[patch].center);
    appendUnique(path, projectedGoal.point);
    path.cost = pathLength(path);
    for (std::size_t index = 1; index < chain.size(); ++index)
        path.cost += snapshot.settings.normalChangeCost * normalAngle(
            snapshot.patches[chain[index - 1]].normal,
            snapshot.patches[chain[index]].normal) + options.traversal.fixedTraversalCost;

    {
        std::shared_lock lock(implementation_->mutex);
        if (implementation_->revision != snapshot.revision)
            return {PathStatus::staleVolume, {},
                    "surface graph changed during the query"};
    }
    return {PathStatus::success, std::move(path), {}};
}

bool SurfaceNavigationProvider::setPatchEnabled(
    SurfacePatchId id, bool enabled) {
    if (!implementation_ || id == 0) return false;
    std::unique_lock lock(implementation_->mutex);
    const auto found = std::find_if(
        implementation_->patches.begin(), implementation_->patches.end(),
        [&](const Patch& patch) { return patch.id == id; });
    if (found == implementation_->patches.end()) return false;
    if (found->enabled != enabled) {
        found->enabled = enabled;
        ++implementation_->revision;
    }
    return true;
}

std::optional<SurfacePatchInfo> SurfaceNavigationProvider::patch(
    SurfacePatchId id) const {
    if (!implementation_ || id == 0) return std::nullopt;
    std::shared_lock lock(implementation_->mutex);
    const auto found = std::find_if(
        implementation_->patches.begin(), implementation_->patches.end(),
        [&](const Patch& patch) { return patch.id == id; });
    if (found == implementation_->patches.end()) return std::nullopt;
    return SurfacePatchInfo{found->id, found->triangle, found->center,
                            found->normal, found->neighbours.size(),
                            found->enabled};
}

std::vector<SurfacePatchInfo> SurfaceNavigationProvider::patches() const {
    std::vector<SurfacePatchInfo> result;
    if (!implementation_) return result;
    std::shared_lock lock(implementation_->mutex);
    result.reserve(implementation_->patches.size());
    for (const Patch& patch : implementation_->patches)
        result.push_back({patch.id, patch.triangle, patch.center, patch.normal,
                          patch.neighbours.size(), patch.enabled});
    return result;
}

std::uint64_t SurfaceNavigationProvider::revision() const noexcept {
    if (!implementation_) return 0;
    std::shared_lock lock(implementation_->mutex);
    return implementation_->revision;
}

} // namespace beyond_the_stars
