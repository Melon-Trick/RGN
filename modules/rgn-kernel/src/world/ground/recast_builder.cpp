// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/world/ground.h>
#include "recast_context.h"
#include "Recast.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cfenv>
#include <cmath>
#include <cstring>
#include <limits>
#include <vector>

namespace rgn {
namespace {
namespace backend = ground_backend;
using ground_detail::BackendStop;
using ground_detail::RecastMemory;
using Status = GroundBuildStatus;
void require(bool condition, Status status) {
    if (!condition)
        throw status;
}
class BuildContext final : public backend::rcContext {
public:
    BuildContext() : backend::rcContext(true) {}
    bool refused{};

private:
    void doLog(backend::rcLogCategory category, const char*, int) override {
        // Recast can log lost connections/failed triangulation yet return true.
        // Preserve refusal; no parsing, file IO or partial-topology publication.
        refused =
            refused || category == backend::RC_LOG_ERROR || category == backend::RC_LOG_WARNING;
    }
};
void check(bool succeeded, const BuildContext& context) {
    require(succeeded && !context.refused, Status::backendFailure);
}
class Scratch final : public std::pmr::memory_resource {
public:
    explicit Scratch(RecastMemory& memory) : memory_(memory) {}

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        require(alignment <= alignof(std::max_align_t), Status::numericRange);
        return memory_.allocate(bytes);
    }
    void do_deallocate(void* pointer, std::size_t, std::size_t) override {
        RecastMemory::release(pointer);
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
    RecastMemory& memory_;
};
struct Configuration {
    float cs, ch;
    std::array<float, 3> low, high;
    int width, depth, height, radius, climb;
};

struct TopologyKey {
    std::array<std::uint32_t, 10> floatBits;
    std::array<int, 9> integers;
    bool operator==(const TopologyKey&) const = default;
};

TopologyKey topologyKey(const Configuration& c, const GroundSettings& settings) noexcept {
    const auto bits = [](float value) { return std::bit_cast<std::uint32_t>(value); };
    return {{bits(c.cs),
             bits(c.ch),
             bits(c.low[0]),
             bits(c.low[1]),
             bits(c.low[2]),
             bits(c.high[0]),
             bits(c.high[1]),
             bits(c.high[2]),
             bits(settings.maximumSlopeDegrees),
             bits(settings.maximumContourErrorCells)},
            {c.width,
             c.depth,
             c.height,
             c.radius,
             c.climb,
             settings.minimumRegionAreaCells,
             settings.mergeRegionAreaCells,
             settings.maximumEdgeLengthCells,
             settings.maximumVerticesPerPolygon}};
}

struct Topology {
    Topology(std::size_t bytes, std::pmr::memory_resource& upstream)
        : upstream(upstream), quota(bytes, upstream), vertexData(&quota), polygonData(&quota),
          cornerData(&quota), inputVertices(&quota) {}

    std::pmr::memory_resource& upstream;
    QuotaResource quota;
    std::pmr::vector<Vec3> vertexData;
    std::pmr::vector<GroundPolygon> polygonData;
    std::pmr::vector<GroundCorner> cornerData;
    std::pmr::vector<float> inputVertices;
    std::optional<TopologyKey> key;
};

class Mesh final : public GroundMesh {
public:
    Mesh(const GroundBuildInput& input,
         GroundSettings settings,
         std::shared_ptr<const Topology> topology)
        : topology_(std::move(topology)), frame_(input.frame), settings_(settings),
          revision_(input.revision) {}
    std::span<const Vec3> vertices() const noexcept override {
        return topology_->vertexData;
    }
    std::span<const GroundPolygon> polygons() const noexcept override {
        return topology_->polygonData;
    }
    std::span<const GroundCorner> corners() const noexcept override {
        return topology_->cornerData;
    }
    GroundFrame frame() const noexcept override {
        return frame_;
    }
    GroundSettings settings() const noexcept override {
        return settings_;
    }
    SourceRevision revision() const noexcept override {
        return revision_;
    }
    const std::shared_ptr<const Topology>& topology() const noexcept {
        return topology_;
    }

private:
    std::shared_ptr<const Topology> topology_;
    GroundFrame frame_;
    GroundSettings settings_;
    SourceRevision revision_;
};
template <class T>
auto owned(T* value, void (*free)(T*)) {
    require(value != nullptr, Status::backendFailure);
    return std::unique_ptr<T, void (*)(T*)>(value, free);
}
float localFloat(double value, double error) {
    require(std::isfinite(value) && std::abs(value) <= std::numeric_limits<float>::max(),
            Status::numericRange);
    const auto converted = static_cast<float>(value);
    require(std::abs(static_cast<double>(converted) - value) <= error, Status::precisionLoss);
    return converted;
}
int integer(double value) {
    require(std::isfinite(value) && value >= 0 && value <= std::numeric_limits<int>::max(),
            Status::numericRange);
    return static_cast<int>(value);
}
Configuration
configure(const GroundBuildInput& input, const GroundSettings& s, GroundBuildLimits limits) {
    require(std::isfinite(s.cellSize) && s.cellSize > 0 && std::isfinite(s.cellHeight)
                && s.cellHeight > 0 && std::isfinite(s.bodyHeight) && s.bodyHeight > 0
                && std::isfinite(s.bodyRadius) && s.bodyRadius >= 0 && std::isfinite(s.maximumClimb)
                && s.maximumClimb >= 0 && std::isfinite(s.maximumSlopeDegrees)
                && s.maximumSlopeDegrees >= 0 && s.maximumSlopeDegrees < 90
                && std::isfinite(s.maximumContourErrorCells) && s.maximumContourErrorCells >= 0
                && s.maximumEdgeLengthCells >= 0 && s.minimumRegionAreaCells >= 0
                && s.mergeRegionAreaCells >= 0 && s.maximumVerticesPerPolygon >= 3
                && s.maximumVerticesPerPolygon < backend::RC_MESH_NULL_IDX
                && std::isfinite(s.maximumInputError) && s.maximumInputError >= 0,
            Status::invalidSettings);
    require(input.frame.toLocal(input.frame.origin).has_value(), Status::invalidInput);
    const auto low = input.localBounds.minimum(), high = input.localBounds.maximum();
    require(high.x > low.x && high.y > low.y && high.z > low.z, Status::invalidInput);
    Configuration c{};
    c.cs = localFloat(s.cellSize, s.maximumInputError);
    c.ch = localFloat(s.cellHeight, s.maximumInputError);
    require(c.cs > 0 && c.ch > 0, Status::precisionLoss);
    require(std::isfinite(1.F / c.cs) && std::isfinite(1.F / c.ch), Status::numericRange);
    c.low = {localFloat(low.x, s.maximumInputError),
             localFloat(low.y, s.maximumInputError),
             localFloat(low.z, s.maximumInputError)};
    c.high = {localFloat(high.x, s.maximumInputError),
              localFloat(high.y, s.maximumInputError),
              localFloat(high.z, s.maximumInputError)};
    for (std::size_t axis = 0; axis < c.low.size(); ++axis)
        require(c.high[axis] > c.low[axis] && std::isfinite(c.high[axis] - c.low[axis]),
                Status::precisionLoss);
    // Recast rounds grid dimensions to the nearest cell (half upward). Check
    // the exact float expression before upstream converts it to signed int.
    c.width = integer((c.high[0] - c.low[0]) / c.cs + .5F);
    c.depth = integer((c.high[2] - c.low[2]) / c.cs + .5F);
    const auto vertical = std::ceil((static_cast<double>(c.high[1]) - c.low[1]) / c.ch);
    require(c.width > 0 && c.depth > 0, Status::invalidSettings);
    require(c.width < backend::RC_MESH_NULL_IDX && c.depth < backend::RC_MESH_NULL_IDX
                && vertical <= backend::RC_SPAN_MAX_HEIGHT,
            Status::numericRange);
    // Contour squared diagonals and edge lengths are signed-int expressions
    // upstream. Derive the supported numeric range before entering those loops.
    const auto square = [](int value) { return static_cast<std::uint64_t>(value) * value; };
    require(square(c.width) + square(c.depth) <= std::numeric_limits<int>::max()
                && square(s.maximumEdgeLengthCells) <= std::numeric_limits<int>::max(),
            Status::numericRange);
    const auto cells = static_cast<std::size_t>(c.width) * c.depth;
    require(cells <= limits.maximumCells, Status::cellLimit);
    // Each column has at most one non-overlapping span per vertical voxel.
    // Contours store four integers per edge/span; this conservative numeric
    // envelope prevents their signed indexing from overflowing, independently
    // of the user's (potentially much larger) byte/work limits.
    require(cells <= static_cast<std::size_t>(std::numeric_limits<int>::max() / 4)
                         / (static_cast<std::size_t>(vertical) + 1),
            Status::numericRange);
    c.height = integer(std::ceil(s.bodyHeight / c.ch));
    c.radius = integer(std::ceil(s.bodyRadius / c.cs));
    c.climb = integer(std::floor(s.maximumClimb / c.ch));
    constexpr int minimumWalkableHeight = 3; // Recast rcConfig's documented voxel invariant.
    require(c.height >= minimumWalkableHeight, Status::invalidSettings);
    // Erosion's unsigned-byte distance field reserves 255 for infinity and
    // compares radius*2. Larger bodies cannot be represented by this backend.
    require(
        c.radius <= (std::numeric_limits<unsigned char>::max() - 1) / 2
            && c.height
                   <= std::numeric_limits<unsigned char>::max() // rcCompactSpan::h is eight bits.
            && c.climb <= backend::RC_SPAN_MAX_HEIGHT,
        Status::numericRange);
    require(std::isfinite(c.high[1] + c.height * c.ch),
            Status::numericRange); // compact field expands this bound.
    return c;
}
void exportMesh(const backend::rcPolyMesh& source, Topology& target, RecastMemory& memory) {
    require(source.nverts >= 0 && source.nverts < backend::RC_MESH_NULL_IDX && source.npolys > 0
                && source.npolys < backend::RC_BORDER_REG && source.nvp >= 3,
            Status::numericRange);
    // For V vertices/P polygons/C stored corners: O(V+C) copy, O(V+P+C)
    // retained bytes, O(1) scratch besides the backend mesh. Reserve upper
    // corner capacity once; no geometry retained per search/agent. PMR and
    // upstream allocation/reclamation costs are excluded. No speedup claimed.
    target.vertexData.reserve(source.nverts);
    target.polygonData.reserve(source.npolys);
    target.cornerData.reserve(static_cast<std::size_t>(source.npolys) * source.nvp);
    for (int index = 0; index < source.nverts; ++index) {
        memory.charge(1);
        const auto* vertex = source.verts + index * 3;
        const Vec3 local{source.bmin[0] + static_cast<double>(vertex[0]) * source.cs,
                         source.bmin[1] + static_cast<double>(vertex[1]) * source.ch,
                         source.bmin[2] + static_cast<double>(vertex[2]) * source.cs};
        require(local.finite(), Status::numericRange);
        target.vertexData.push_back(local);
    }
    for (int index = 0; index < source.npolys; ++index) {
        memory.charge(1);
        const auto* polygon = source.polys + static_cast<std::size_t>(index) * source.nvp * 2;
        const auto first = target.cornerData.size();
        Vec3 localCenter{};
        for (int corner = 0; corner < source.nvp && polygon[corner] != backend::RC_MESH_NULL_IDX;
             ++corner) {
            memory.charge(1);
            require(polygon[corner] < source.nverts, Status::backendFailure);
            const auto neighbor = polygon[source.nvp + corner];
            require(neighbor == backend::RC_MESH_NULL_IDX || neighbor < source.npolys,
                    Status::backendFailure);
            target.cornerData.push_back({polygon[corner],
                                         neighbor == backend::RC_MESH_NULL_IDX
                                             ? std::nullopt
                                             : std::optional<std::uint32_t>{neighbor}});
            const auto* vertex = source.verts + polygon[corner] * 3;
            localCenter = localCenter
                          + Vec3{static_cast<double>(vertex[0]),
                                 static_cast<double>(vertex[1]),
                                 static_cast<double>(vertex[2])};
        }
        const auto count = target.cornerData.size() - first;
        require(count >= 3, Status::backendFailure);
        localCenter = localCenter / static_cast<double>(count);
        const Vec3 center{source.bmin[0] + localCenter.x * source.cs,
                          source.bmin[1] + localCenter.y * source.ch,
                          source.bmin[2] + localCenter.z * source.cs};
        require(center.finite(), Status::numericRange);
        target.polygonData.push_back({first, count, center});
    }
}
GroundBuildResult buildGround(const GroundBuildInput& input,
                              const GroundSettings& settings,
                              GroundBuildLimits limits,
                              WorkBudget& work,
                              std::pmr::memory_resource& upstream,
                              bool retainWitness,
                              const Mesh* resident) {
    GroundBuildResult result{Status::backendFailure, {}, {}};
    const auto before = work.used();
    RecastMemory memory(limits.maximumTemporaryBytes, work, upstream);
    std::shared_ptr<Topology> candidate;
    try {
        ground_detail::RecastScope scope(memory);
        memory.charge(1);
        const auto c = configure(input, settings, limits);
        result.statistics.cellsX = c.width;
        result.statistics.cellsZ = c.depth;
        result.statistics.heightVoxels = c.height;
        result.statistics.radiusVoxels = c.radius;
        result.statistics.climbVoxels = c.climb;
        require(input.triangles.size()
                    <= static_cast<std::size_t>(std::numeric_limits<int>::max() / 9),
                Status::numericRange);
        require(!input.triangles.empty(), Status::empty);
        Scratch scratch(memory);
        std::pmr::vector<float> vertices(&scratch);
        std::pmr::vector<int> triangles(&scratch);
        std::pmr::vector<unsigned char> areas(input.triangles.size(), &scratch);
        vertices.reserve(input.triangles.size() * 9);
        triangles.reserve(input.triangles.size() * 3);
        for (const auto& triangle : input.triangles) {
            memory.charge(1);
            std::array<Vec3, 3> local{};
            std::size_t index{};
            for (const auto world : {triangle.a, triangle.b, triangle.c}) {
                const auto value = input.frame.toLocal(world);
                require(value && input.localBounds.classify(*value) == PointRelation::inside,
                        Status::invalidInput);
                local[index++] = *value;
                const Vec3 converted{localFloat(value->x, settings.maximumInputError),
                                     localFloat(value->y, settings.maximumInputError),
                                     localFloat(value->z, settings.maximumInputError)};
                const auto roundTrip = input.frame.toWorld(converted);
                require(roundTrip && std::abs(roundTrip->x - world.x) <= settings.maximumInputError
                            && std::abs(roundTrip->y - world.y) <= settings.maximumInputError
                            && std::abs(roundTrip->z - world.z) <= settings.maximumInputError,
                        Status::precisionLoss);
                triangles.push_back(static_cast<int>(vertices.size() / 3));
                vertices.insert(vertices.end(),
                                {static_cast<float>(converted.x),
                                 static_cast<float>(converted.y),
                                 static_cast<float>(converted.z)});
            }
            require(cross(local[1] - local[0], local[2] - local[0]).unit().has_value(),
                    Status::invalidInput);
            // Validate the actual float arithmetic used by Recast's normal
            // calculation, including underflow/collapse after conversion.
            // A finite double triangle alone cannot establish this property.
            const auto* start = vertices.data() + vertices.size() - 9;
            float first[3], second[3], normal[3];
            backend::rcVsub(first, start + 3, start);
            backend::rcVsub(second, start + 6, start);
            backend::rcVcross(normal, first, second);
            const auto squared =
                normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2];
            require(std::isfinite(squared) && squared > 0, Status::numericRange);
        }
        auto effective = settings;
        effective.cellSize = c.cs;
        effective.cellHeight = c.ch;
        const auto key = retainWitness ? std::optional{topologyKey(c, settings)} : std::nullopt;
        if (resident && key) {
            const auto& existing = resident->topology();
            if (&existing->upstream == &upstream && existing->key == key
                && existing->inputVertices.size() == vertices.size()
                && existing->quota.resident() <= limits.maximumRetainedBytes) {
                // O(T) bitwise comparison for T prepared triangles, O(1)
                // comparison scratch. Preserve winding, order and signed zero.
                memory.charge(input.triangles.size());
                if (std::memcmp(existing->inputVertices.data(),
                                vertices.data(),
                                vertices.size() * sizeof(float))
                    == 0) {
                    result.mesh = std::make_unique<Mesh>(input, effective, existing);
                    result.status = Status::built;
                    result.statistics.work = work.used() - before;
                    result.statistics.peakTemporaryBytes = memory.peak();
                    result.statistics.retainedBytes = existing->quota.resident();
                    result.statistics.peakRetainedBytes = existing->quota.resident();
                    result.statistics.controlBytes = sizeof(Mesh);
                    result.statistics.topologyReused = true;
                    return result;
                }
            }
        }
        BuildContext context;
        auto field = owned(backend::rcAllocHeightfield(), backend::rcFreeHeightField);
        check(backend::rcCreateHeightfield(
                  &context, *field, c.width, c.depth, c.low.data(), c.high.data(), c.cs, c.ch),
              context);
        const auto triangleCount = static_cast<int>(input.triangles.size());
        backend::rcMarkWalkableTriangles(&context,
                                         settings.maximumSlopeDegrees,
                                         vertices.data(),
                                         triangleCount * 3,
                                         triangles.data(),
                                         triangleCount,
                                         areas.data());
        check(backend::rcRasterizeTriangles(&context,
                                            vertices.data(),
                                            triangleCount * 3,
                                            triangles.data(),
                                            areas.data(),
                                            triangleCount,
                                            *field,
                                            c.climb),
              context);
        backend::rcFilterLowHangingWalkableObstacles(&context, c.climb, *field);
        backend::rcFilterLedgeSpans(&context, c.height, c.climb, *field);
        const auto spanCount = backend::rcFilterAndCountWalkableSpans(&context, c.height, *field);
        auto compact =
            owned(backend::rcAllocCompactHeightfield(), backend::rcFreeCompactHeightfield);
        check(backend::rcBuildCompactHeightfield(
                  &context, c.height, c.climb, *field, spanCount, *compact),
              context);
        field.reset();
        require(compact->spanCount > 0, Status::empty);
        check(backend::rcErodeWalkableArea(&context, c.radius, *compact), context);
        check(backend::rcBuildDistanceField(&context, *compact), context);
        check(backend::rcBuildRegions(&context,
                                      *compact,
                                      0,
                                      settings.minimumRegionAreaCells,
                                      settings.mergeRegionAreaCells),
              context);
        auto contours = owned(backend::rcAllocContourSet(), backend::rcFreeContourSet);
        check(backend::rcBuildContours(&context,
                                       *compact,
                                       settings.maximumContourErrorCells,
                                       settings.maximumEdgeLengthCells,
                                       *contours,
                                       backend::RC_CONTOUR_TESS_WALL_EDGES),
              context);
        std::uint64_t totalVertices{}, totalTriangles{};
        for (int index = 0; index < contours->nconts; ++index) {
            memory.charge(1);
            const auto count = contours->conts[index].nverts;
            if (count >= 3) {
                totalVertices += count;
                totalTriangles += count - 2;
            }
        }
        require(totalTriangles > 0, Status::empty);
        require(totalVertices < backend::RC_MESH_NULL_IDX - 1
                    && totalTriangles < backend::RC_BORDER_REG
                    && totalTriangles * settings.maximumVerticesPerPolygon * 2
                           <= std::numeric_limits<int>::max(),
                Status::numericRange);
        auto mesh = owned(backend::rcAllocPolyMesh(), backend::rcFreePolyMesh);
        check(backend::rcBuildPolyMesh(
                  &context, *contours, settings.maximumVerticesPerPolygon, *mesh),
              context);
        require(mesh->npolys > 0, Status::empty);
        candidate = std::make_shared<Topology>(limits.maximumRetainedBytes, upstream);
        exportMesh(*mesh, *candidate, memory);
        if (key && input.triangles.size() <= work.limit() - work.used()
            && vertices.size()
                   <= (limits.maximumRetainedBytes - candidate->quota.resident()) / sizeof(float)) {
            // O(T) copy and retained floats for T triangles. A normal build
            // keeps no witness. Tight work or retained quotas can omit it.
            memory.charge(input.triangles.size());
            candidate->inputVertices.assign(vertices.begin(), vertices.end());
            candidate->key = key;
        }
        result.mesh = std::make_unique<Mesh>(input, effective, candidate);
        result.status = Status::built;
    } catch (Status status) {
        result.status = status;
    } catch (BackendStop stop) {
        result.status = stop == BackendStop::workLimit         ? Status::workLimit
                        : stop == BackendStop::invalidTopology ? Status::backendFailure
                        : stop == BackendStop::reentrant       ? Status::reentrant
                                                               : Status::numericRange;
    } catch (const std::bad_alloc&) {
        result.status = memory.exhausted()                          ? Status::temporaryMemoryLimit
                        : candidate && candidate->quota.exhausted() ? Status::retainedMemoryLimit
                                                                    : Status::allocationFailure;
    } catch (...) {
        result.status = Status::resourceFailure;
    }
    result.statistics.work = work.used() - before;
    result.statistics.peakTemporaryBytes = memory.peak();
    if (candidate) {
        result.statistics.controlBytes = sizeof(Topology) + (result.mesh ? sizeof(Mesh) : 0);
        result.statistics.peakRetainedBytes = candidate->quota.peak();
        if (result.status == Status::built) {
            result.statistics.retainedBytes = candidate->quota.resident();
        }
    }
    return result;
}
} // namespace

GroundBuildResult RecastGroundBuilder::build(const GroundBuildInput& input,
                                             const GroundSettings& settings,
                                             GroundBuildLimits limits,
                                             WorkBudget& work,
                                             std::pmr::memory_resource& upstream) const {
    return buildGround(input, settings, limits, work, upstream, false, nullptr);
}

GroundBuildResult RecastGroundBuilder::buildWithTopologyReuse(const GroundBuildInput& input,
                                                              const GroundSettings& settings,
                                                              GroundBuildLimits limits,
                                                              WorkBudget& work,
                                                              std::pmr::memory_resource& upstream,
                                                              const GroundMesh* resident) const {
    return buildGround(input,
                       settings,
                       limits,
                       work,
                       upstream,
                       std::fegetround() == FE_TONEAREST,
                       dynamic_cast<const Mesh*>(resident));
}
} // namespace rgn
