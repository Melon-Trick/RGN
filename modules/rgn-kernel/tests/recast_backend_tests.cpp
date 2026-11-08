// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "Recast.h"
#include "RecastAlloc.h"
#include "recast_context.h"
#include "contour_walk.h"
#include "support/tracking_resource.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <latch>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

namespace {
namespace backend = rgn::ground_backend;
using rgn::ground_detail::BackendStop;
using rgn::ground_detail::RecastMemory;
using rgn::ground_detail::RecastScope;
using rgn_tests::TrackingResource;
constexpr std::size_t memoryLimit = 1 << 24;
constexpr std::uint64_t workLimit = 100000000;
void require(bool test, const char* message) {
    if (!test)
        throw std::runtime_error(message);
}
template <class T>
auto owned(T* pointer, void (*free)(T*)) {
    require(pointer != nullptr, "backend allocation returned null");
    return std::unique_ptr<T, void (*)(T*)>(pointer, free);
}
struct MeshSummary {
    int polygons, vertices;
    std::uint64_t topology;
};
MeshSummary pipeline(RecastMemory& memory) {
    RecastScope scope(memory);
    backend::rcContext context(false);
    // Fixture only: Y-up floor, winding gives positive Y normals. No runtime defaults.
    constexpr float vertices[]{0, 0, 0, 0, 0, 20, 20, 0, 20, 20, 0, 0};
    constexpr int triangles[]{0, 1, 2, 0, 2, 3};
    constexpr float minimum[]{-2, -1, -2}, maximum[]{22, 5, 22};
    std::array<unsigned char, 2> areas{};
    auto field = owned(backend::rcAllocHeightfield(), backend::rcFreeHeightField);
    require(backend::rcCreateHeightfield(&context, *field, 48, 48, minimum, maximum, .5F, .25F),
            "heightfield");
    backend::rcMarkWalkableTriangles(&context, 45, vertices, 4, triangles, 2, areas.data());
    require(
        backend::rcRasterizeTriangles(&context, vertices, 4, triangles, areas.data(), 2, *field, 1),
        "rasterization");
    backend::rcFilterLowHangingWalkableObstacles(&context, 1, *field);
    backend::rcFilterLedgeSpans(&context, 8, 1, *field);
    const auto spanCount = backend::rcFilterAndCountWalkableSpans(&context, 8, *field);
    auto compact = owned(backend::rcAllocCompactHeightfield(), backend::rcFreeCompactHeightfield);
    require(backend::rcBuildCompactHeightfield(&context, 8, 1, *field, spanCount, *compact),
            "compact field");
    field.reset();
    require(backend::rcErodeWalkableArea(&context, 1, *compact), "erosion");
    require(backend::rcBuildDistanceField(&context, *compact), "distance field");
    require(backend::rcBuildRegions(&context, *compact, 0, 0, 0), "regions");
    auto contours = owned(backend::rcAllocContourSet(), backend::rcFreeContourSet);
    require(backend::rcBuildContours(
                &context, *compact, 1.3F, 12, *contours, backend::RC_CONTOUR_TESS_WALL_EDGES),
            "contours");
    auto mesh = owned(backend::rcAllocPolyMesh(), backend::rcFreePolyMesh);
    require(backend::rcBuildPolyMesh(&context, *contours, 6, *mesh), "polygon mesh");
    require(mesh->npolys > 0 && mesh->nverts >= 3, "empty floor topology");
    std::uint64_t digest{};
    for (int vertex = 0; vertex < mesh->nverts * 3; ++vertex)
        digest = digest * 31 + mesh->verts[vertex];
    return {mesh->npolys, mesh->nverts, digest};
}
auto compactFixture(int width, int depth, const std::vector<unsigned char>& occupied) {
    auto compact = owned(backend::rcAllocCompactHeightfield(), backend::rcFreeCompactHeightfield);
    compact->width = width;
    compact->height = depth;
    compact->cs = 1;
    compact->ch = 1;
    compact->maxRegions = 1;
    compact->bmax[0] = static_cast<float>(width);
    compact->bmax[1] = 32;
    compact->bmax[2] = static_cast<float>(depth);
    const auto cells = static_cast<std::size_t>(width) * depth;
    const auto spans = static_cast<std::size_t>(std::count(occupied.begin(), occupied.end(), 1));
    compact->spanCount = static_cast<int>(spans);
    compact->cells =
        ::new (backend::rcAlloc(cells * sizeof(backend::rcCompactCell), backend::RC_ALLOC_PERM))
            backend::rcCompactCell[cells]{};
    compact->spans =
        ::new (backend::rcAlloc(spans * sizeof(backend::rcCompactSpan), backend::RC_ALLOC_PERM))
            backend::rcCompactSpan[spans]{};
    compact->areas = ::new (backend::rcAlloc(spans, backend::RC_ALLOC_PERM)) unsigned char[spans]{};
    int index{};
    for (int z = 0; z < depth; ++z)
        for (int x = 0; x < width; ++x) {
            const auto column = x + z * width;
            auto& cell = compact->cells[column];
            cell.index = index;
            if (!occupied[column])
                continue;
            cell.count = 1;
            auto& span = compact->spans[index];
            span.reg = 1;
            span.h = 255;
            compact->areas[index++] = backend::RC_WALKABLE_AREA;
            for (int direction = 0; direction < 4; ++direction) {
                const auto nx = x + backend::rcGetDirOffsetX(direction),
                           nz = z + backend::rcGetDirOffsetY(direction);
                const auto edge =
                    nx < 0 || nx >= width || nz < 0 || nz >= depth || !occupied[nx + nz * width];
                backend::rcSetCon(span, direction, edge ? backend::RC_NOT_CONNECTED : 0);
            }
        }
    return compact;
}
void holePipeline(RecastMemory& memory) {
    RecastScope scope(memory);
    std::vector<unsigned char> occupied(16 * 16, 1);
    for (int z : {3, 7, 11})
        for (int x : {3, 7, 11})
            occupied[x + z * 16] = 0;
    auto compact = compactFixture(16, 16, occupied);
    struct Context final : backend::rcContext {
        Context() : backend::rcContext(true) {}
        bool refused{};
        unsigned progress{};
        void doLog(backend::rcLogCategory category, const char*, int) override {
            refused =
                refused || category == backend::RC_LOG_WARNING || category == backend::RC_LOG_ERROR;
            if (category == backend::RC_LOG_PROGRESS)
                ++progress;
        }
    } context;
    auto contours = owned(backend::rcAllocContourSet(), backend::rcFreeContourSet);
    require(backend::rcBuildContours(&context, *compact, .1F, 0, *contours, 0),
            "holes contour build");
    require(contours->nconts == 10, "hole contour entries missing");
    require(!context.refused && context.progress > 0,
            "successful contour growth treated as an incomplete build");
}
void longContours() {
    for (const auto [width, depth] : {std::pair{12000, 3}, std::pair{3, 12000}}) {
        TrackingResource upstream;
        rgn::WorkBudget work(workLimit);
        RecastMemory memory(memoryLimit, work, upstream);
        RecastScope scope(memory);
        auto compact = compactFixture(width, depth, std::vector<unsigned char>(width * depth, 1));
        const auto count = static_cast<std::size_t>(compact->spanCount);
        std::vector<unsigned char> flags(count);
        std::vector<unsigned short> regions(count, 1);
        for (int z = 0; z < depth; ++z)
            for (int x = 0; x < width; ++x) {
                const auto index = x + z * width;
                for (int direction = 0; direction < 4; ++direction) {
                    if (backend::rcGetCon(compact->spans[index], direction)
                        == backend::RC_NOT_CONNECTED)
                        flags[index] |= 1 << direction;
                }
            }
        backend::rcIntArray polygon(4 * 2 * (width + depth));
        polygon.clear();
        backend::tracePolygonContour(0, 0, 0, *compact, flags.data(), polygon);
        const auto polygonComplete = polygon.size() / 4 == 2 * (width + depth)
                                     && std::all_of(flags.begin(),
                                                    flags.end(),
                                                    [](unsigned char flag) { return flag == 0; });
        backend::rcIntArray neighbors(4);
        neighbors.clear();
        const auto before = work.used();
        backend::traceRegionContour(0, 0, 0, 0, *compact, regions.data(), neighbors);
        const auto regionWork = work.used() - before;
        std::printf("long-contour width=%d depth=%d vertices=%d expected=%d region-work=%llu\n",
                    width,
                    depth,
                    polygon.size() / 4,
                    2 * (width + depth),
                    static_cast<unsigned long long>(regionWork));
        require(polygonComplete, "polygon contour silently truncated before closure");
        require(neighbors.size() == 1 && neighbors[0] == 0 && regionWork > 40000,
                "region contour silently truncated before closure");
        // Non-reciprocal links: valid addresses, but a walk enters a cycle
        // outside its initial state. The structural guard must refuse it.
        const auto originalFirst = compact->spans[0], originalSecond = compact->spans[1];
        for (int direction = 0; direction < 4; ++direction) {
            backend::rcSetCon(compact->spans[0], direction, backend::RC_NOT_CONNECTED);
            backend::rcSetCon(compact->spans[1], direction, backend::RC_NOT_CONNECTED);
        }
        backend::rcSetCon(compact->spans[0], 2, 0);
        neighbors.clear();
        bool invalid{};
        try {
            backend::traceRegionContour(0, 0, 0, 0, *compact, regions.data(), neighbors);
        } catch (BackendStop reason) {
            invalid = reason == BackendStop::invalidTopology;
        }
        require(invalid, "non-closing topology returned a partial contour");
        compact->spans[0] = originalFirst;
        compact->spans[1] = originalSecond;
        // Missing boundary flags must also refuse instead of an early return.
        std::fill(flags.begin(), flags.end(), 0);
        flags[0] = 1;
        polygon.clear();
        invalid = false;
        try {
            backend::tracePolygonContour(0, 0, 0, *compact, flags.data(), polygon);
        } catch (BackendStop reason) {
            invalid = reason == BackendStop::invalidTopology;
        }
        require(invalid, "missing edge returned a partial polygon");
        // Leave enough credits to cross the old cap, but not close the actual
        // contour. No memory refund or new grant may make this succeed.
        neighbors.clear();
        constexpr std::uint64_t remaining = 43000;
        require(work.consume(work.limit() - work.used() - remaining), "work fixture grant");
        bool exhausted{};
        try {
            backend::traceRegionContour(0, 0, 0, 0, *compact, regions.data(), neighbors);
        } catch (BackendStop reason) {
            exhausted = reason == BackendStop::workLimit;
        }
        require(exhausted && work.exhausted(), "long traversal ignored cumulative work refusal");
    }
}
void generation() {
    TrackingResource upstream;
    rgn::WorkBudget work(workLimit);
    RecastMemory memory(memoryLimit, work, upstream);
    const auto first = pipeline(memory);
    require(memory.resident() == 0 && upstream.live == 0, "successful build retained temporaries");
    const auto before = work.used();
    const auto second = pipeline(memory);
    require(first.polygons == second.polygons && first.vertices == second.vertices
                && first.topology == second.topology && work.used() == before * 2,
            "deterministic pipeline/credit reuse");
    std::printf(
        "backend-probe polygons=%d vertices=%d peak=%zu work-per-build=%llu allocations=%zu\n",
        first.polygons,
        first.vertices,
        memory.peak(),
        static_cast<unsigned long long>(before),
        upstream.allocations);
    longContours();
    TrackingResource holes;
    rgn::WorkBudget holeWork(workLimit);
    RecastMemory holeMemory(memoryLimit, holeWork, holes);
    holePipeline(holeMemory);
    require(holes.live == 0, "successful contour growth leaked");
}
void ownership() {
    TrackingResource upA, upB;
    rgn::WorkBudget workA(workLimit), workB(workLimit);
    {
        RecastMemory a(4096, workA, upA), b(4096, workB, upB);
        void* fromA{};
        {
            RecastScope scope(a);
            fromA = backend::rcAlloc(64, backend::RC_ALLOC_PERM);
        }
        require(a.resident() > 64 && workA.used() == 64, "allocation accounting");
        {
            RecastScope scope(b);
            auto* fromB = backend::rcAlloc(32, backend::RC_ALLOC_TEMP);
            backend::rcFree(fromA);
            require(upA.live == 0 && b.resident() == upB.live && workB.used() == 32,
                    "free used active rather than block owner");
            backend::rcFree(fromB);
        }
        require(upB.live == 0 && workA.used() == 64 && workB.used() == 32, "cleanup refunded work");
        {
            RecastScope scope(a);
            static_cast<void>(backend::rcAlloc(128, backend::RC_ALLOC_TEMP));
        }
        // Intentional orphan simulates a raw allocation whose cleanup was bypassed.
        require(upA.live > 0, "orphan fixture failed");
    }
    require(upA.live == 0 && upB.live == 0, "owner did not reclaim orphan");
}
void spanPoolBoundary() {
    TrackingResource upstream;
    rgn::WorkBudget work(workLimit);
    {
        RecastMemory memory(memoryLimit, work, upstream);
        RecastScope scope(memory);
        backend::rcContext context(false);
        constexpr int pageSize = backend::RC_SPANS_PER_POOL;
        constexpr float minimum[]{0, 0, 0}, maximum[]{pageSize + 1, 4, 1};
        auto field = owned(backend::rcAllocHeightfield(), backend::rcFreeHeightField);
        require(
            backend::rcCreateHeightfield(&context, *field, pageSize + 1, 1, minimum, maximum, 1, 1),
            "span pool heightfield");
        const auto insert = [&](int column, unsigned short height, unsigned char area) {
            return backend::rcAddSpan(&context, *field, column, 0, 0, height, area, 1);
        };
        for (int column = 0; column < pageSize - 1; ++column)
            require(insert(column, 1, backend::RC_WALKABLE_AREA), "first page span");
        const auto* firstPage = field->pools;
        auto* recycled = field->spans[0];
        const auto firstPageAllocations = upstream.allocations;
        require(insert(0, 2, backend::RC_NULL_AREA)
                    && insert(pageSize - 1, 1, backend::RC_WALKABLE_AREA)
                    && field->spans[0]->smax == 2
                    && field->spans[0]->area == backend::RC_WALKABLE_AREA && !field->spans[0]->next
                    && field->spans[pageSize - 1] == recycled && field->pools == firstPage
                    && upstream.allocations == firstPageAllocations,
                "the last virgin slot and one recycled slot fill a single page");

        upstream.successfulLimit = firstPageAllocations;
        try {
            static_cast<void>(insert(pageSize, 1, backend::RC_WALKABLE_AREA));
            throw std::runtime_error("span page growth unexpectedly succeeded");
        } catch (const std::bad_alloc&) {
            require(memory.allocationFailed() && field->pools == firstPage
                        && !field->spans[pageSize] && field->spans[pageSize - 1] == recycled,
                    "refused page growth leaves the owned page and columns intact");
        }
    }
    require(!upstream.live, "span page refusal releases the owned page");
}

void aborts() {
    spanPoolBoundary();
    TrackingResource reference;
    rgn::WorkBudget ample(workLimit);
    std::size_t peak{};
    {
        RecastMemory memory(memoryLimit, ample, reference);
        pipeline(memory);
        peak = memory.peak();
    }
    const auto needed = ample.used();
    for (std::size_t boundary = 0; boundary < reference.allocations; ++boundary) {
        TrackingResource upstream;
        upstream.successfulLimit = boundary;
        rgn::WorkBudget work(workLimit);
        bool refused{};
        {
            RecastMemory memory(memoryLimit, work, upstream);
            try {
                pipeline(memory);
            } catch (const std::bad_alloc&) {
                refused = memory.allocationFailed();
            }
        }
        require(refused && upstream.live == 0, "allocation boundary leaked/reported success");
    }
    for (auto cap :
         {std::uint64_t{0}, std::uint64_t{1}, std::uint64_t{1024}, needed / 2, needed - 1}) {
        TrackingResource upstream;
        rgn::WorkBudget work(cap);
        bool refused{};
        {
            RecastMemory memory(memoryLimit, work, upstream);
            try {
                pipeline(memory);
            } catch (BackendStop reason) {
                refused = reason == BackendStop::workLimit;
            }
        }
        require(refused && upstream.live == 0 && work.used() <= cap && work.exhausted(),
                "work abort leaked/reported success");
    }
    for (auto cap : {std::size_t{0}, std::size_t{64}, std::size_t{1024}, peak - 1}) {
        TrackingResource upstream;
        rgn::WorkBudget work(workLimit);
        bool refused{};
        {
            RecastMemory memory(cap, work, upstream);
            try {
                pipeline(memory);
            } catch (const std::bad_alloc&) {
                refused = memory.exhausted();
            }
        }
        require(refused && upstream.live == 0, "memory abort leaked/reported success");
    }
    TrackingResource failing;
    failing.refuse = true;
    rgn::WorkBudget work(workLimit);
    {
        RecastMemory memory(memoryLimit, work, failing);
        try {
            pipeline(memory);
            throw std::runtime_error("upstream allocation unexpectedly succeeded");
        } catch (const std::bad_alloc&) {
            require(memory.allocationFailed() && !memory.exhausted(),
                    "upstream/quota cause conflated");
        }
    }
    require(failing.live == 0, "upstream failure leak");
    TrackingResource holeReference;
    rgn::WorkBudget holeGrant(workLimit);
    {
        RecastMemory memory(memoryLimit, holeGrant, holeReference);
        holePipeline(memory);
    }
    for (std::size_t boundary = 0; boundary < holeReference.allocations; ++boundary) {
        TrackingResource upstream;
        upstream.successfulLimit = boundary;
        rgn::WorkBudget grant(workLimit);
        bool refused{};
        {
            RecastMemory memory(memoryLimit, grant, upstream);
            try {
                holePipeline(memory);
            } catch (const std::bad_alloc&) {
                refused = memory.allocationFailed();
            }
        }
        require(refused && upstream.live == 0,
                "contour growth interruption leaked/reported success");
    }
}
void isolation() {
    TrackingResource upstream;
    rgn::WorkBudget work(workLimit);
    RecastMemory memory(memoryLimit, work, upstream);
    {
        RecastScope outer(memory);
        bool refused{};
        try {
            RecastScope nested(memory);
        } catch (BackendStop reason) {
            refused = reason == BackendStop::reentrant;
        }
        require(refused, "nested build admitted");
        auto* pointer = backend::rcAlloc(32, backend::RC_ALLOC_TEMP);
        backend::rcFree(pointer);
    }
    std::latch entered(2), release(1);
    std::array<bool, 2> valid{};
    const auto action = [&](std::size_t index) {
        TrackingResource parent;
        rgn::WorkBudget localWork(workLimit);
        RecastMemory local(memoryLimit, localWork, parent);
        bool announced{};
        try {
            RecastScope scope(local);
            entered.count_down();
            announced = true;
            release.wait();
            auto* pointer = backend::rcAlloc(32, backend::RC_ALLOC_TEMP);
            backend::rcFree(pointer);
            valid[index] = localWork.used() == 32 && parent.live == 0;
        } catch (...) {
            if (!announced)
                entered.count_down();
        }
    };
    std::thread first(action, 0), second(action, 1);
    entered.wait();
    release.count_down();
    first.join();
    second.join();
    require(valid[0] && valid[1], "thread scopes shared authority");
}
void contracts() {
    bool refused{};
    try {
        static_cast<void>(backend::rcAlloc(16, backend::RC_ALLOC_TEMP));
    } catch (BackendStop reason) {
        refused = reason == BackendStop::unowned;
    }
    require(refused, "unowned allocation fell back to malloc");
    TrackingResource upstream;
    rgn::WorkBudget work(0);
    {
        RecastMemory memory(memoryLimit, work, upstream);
        RecastScope scope(memory);
        backend::rcContext context(false);
        constexpr float vertices[]{0, 0, 0, 0, 0, 1, 1, 0, 1};
        constexpr int triangle[]{0, 1, 2};
        unsigned char area{};
        refused = false;
        try {
            backend::rcMarkWalkableTriangles(&context, 45, vertices, 3, triangle, 1, &area);
        } catch (BackendStop reason) {
            refused = reason == BackendStop::workLimit;
        }
        require(refused && work.exhausted(), "native loop did not charge credits");
    }
    rgn::WorkBudget room(workLimit);
    {
        RecastMemory memory(memoryLimit, room, upstream);
        RecastScope scope(memory);
        refused = false;
        try {
            static_cast<void>(
                backend::rcAlloc(std::numeric_limits<std::size_t>::max(), backend::RC_ALLOC_TEMP));
        } catch (BackendStop reason) {
            refused = reason == BackendStop::numericRange;
        }
        require(refused && upstream.live == 0, "allocation size overflow");
    }
}

void compactRange() {
    TrackingResource upstream;
    rgn::WorkBudget work(workLimit);
    {
        RecastMemory memory(memoryLimit, work, upstream);
        RecastScope scope(memory);
        backend::rcContext context(false);
        constexpr float minimum[]{0, 0, 0}, maximum[]{2, 256, 1};
        const auto stacked = [&](int layers) {
            auto field = owned(backend::rcAllocHeightfield(), backend::rcFreeHeightField);
            require(backend::rcCreateHeightfield(&context, *field, 2, 1, minimum, maximum, 1, 1),
                    "layered heightfield");
            for (int layer = 0; layer < layers; ++layer) {
                const auto lower = static_cast<unsigned short>(3 * layer);
                require(backend::rcAddSpan(
                            &context, *field, 0, 0, lower, lower + 1, backend::RC_WALKABLE_AREA, 0),
                        "layered span");
            }
            require(backend::rcAddSpan(&context, *field, 1, 0, 0, 1, backend::RC_WALKABLE_AREA, 0),
                    "neighbor span");
            return field;
        };
        constexpr int capacity = backend::RC_NOT_CONNECTED;
        auto field = stacked(capacity);
        const auto count = backend::rcFilterAndCountWalkableSpans(&context, 2, *field);
        auto compact =
            owned(backend::rcAllocCompactHeightfield(), backend::rcFreeCompactHeightfield);
        require(count == capacity + 1
                    && backend::rcBuildCompactHeightfield(&context, 2, 1, *field, count, *compact)
                    && compact->spanCount == count && compact->cells[0].count == capacity
                    && compact->cells[1].count == 1,
                "allocation count matches the compact columns at the limit");
        field = stacked(capacity + 1);
        require(backend::rcFilterAndCountWalkableSpans(&context, 3, *field) == 2,
                "filtered low spans do not count against the compact limit");
        field = stacked(capacity + 1);
        bool refused{};
        try {
            static_cast<void>(backend::rcFilterAndCountWalkableSpans(&context, 2, *field));
        } catch (BackendStop reason) {
            refused = reason == BackendStop::numericRange;
        }
        require(refused, "too many surviving layers must refuse before compaction");
    }
    require(!upstream.live, "compact range refusal releases every allocation");
}
} // namespace
int main(int argc, char** argv) {
    if (argc != 2)
        return 2;
    const std::array cases{std::pair{"generation", &generation},
                           std::pair{"ownership", &ownership},
                           std::pair{"aborts", &aborts},
                           std::pair{"isolation", &isolation},
                           std::pair{"contracts", &contracts},
                           std::pair{"compact-range", &compactRange}};
    try {
        for (const auto& [name, test] : cases)
            if (std::string_view(argv[1]) == name) {
                test();
                std::printf("PASS backend %s\n", name);
                return 0;
            }
        return 2;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    } catch (BackendStop reason) {
        std::fprintf(stderr, "Unexpected backend stop %d\n", static_cast<int>(reason));
        return 1;
    }
}
