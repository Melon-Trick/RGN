// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "Recast.h"
#include "RecastAlloc.h"
#include "recast_context.h"
#include "support/tracking_resource.h"
#include <array>
#include <cstdio>
#include <latch>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <utility>

namespace {
namespace backend = rgn::ground_backend;
using rgn::ground_detail::BackendStop;
using rgn::ground_detail::RecastMemory;
using rgn::ground_detail::RecastScope;
using rgn_tests::TrackingResource;
constexpr std::size_t memoryLimit = 1 << 24;
constexpr std::uint64_t workLimit = 100000000;
void require(bool test, const char* message) { if (!test) throw std::runtime_error(message); }
template<class T> auto owned(T* pointer, void (*free)(T*)) {
    require(pointer != nullptr, "backend allocation returned null");
    return std::unique_ptr<T, void (*)(T*)>(pointer, free);
}
struct MeshSummary { int polygons, vertices; std::uint64_t topology; };
MeshSummary pipeline(RecastMemory& memory) {
    RecastScope scope(memory);
    backend::rcContext context(false);
    // Fixture only: Y-up floor, winding gives positive Y normals. No runtime defaults.
    constexpr float vertices[]{0,0,0, 0,0,20, 20,0,20, 20,0,0};
    constexpr int triangles[]{0,1,2, 0,2,3};
    constexpr float minimum[]{-2,-1,-2}, maximum[]{22,5,22};
    std::array<unsigned char, 2> areas{};
    auto field = owned(backend::rcAllocHeightfield(), backend::rcFreeHeightField);
    require(backend::rcCreateHeightfield(&context, *field, 48, 48, minimum, maximum, .5F, .25F), "heightfield");
    backend::rcMarkWalkableTriangles(&context, 45, vertices, 4, triangles, 2, areas.data());
    require(backend::rcRasterizeTriangles(&context, vertices, 4, triangles, areas.data(), 2, *field, 1), "rasterization");
    backend::rcFilterLowHangingWalkableObstacles(&context, 1, *field);
    backend::rcFilterLedgeSpans(&context, 8, 1, *field);
    backend::rcFilterWalkableLowHeightSpans(&context, 8, *field);
    auto compact = owned(backend::rcAllocCompactHeightfield(), backend::rcFreeCompactHeightfield);
    require(backend::rcBuildCompactHeightfield(&context, 8, 1, *field, *compact), "compact field");
    field.reset();
    require(backend::rcErodeWalkableArea(&context, 1, *compact), "erosion");
    require(backend::rcBuildDistanceField(&context, *compact), "distance field");
    require(backend::rcBuildRegions(&context, *compact, 0, 0, 0), "regions");
    auto contours = owned(backend::rcAllocContourSet(), backend::rcFreeContourSet);
    require(backend::rcBuildContours(&context, *compact, 1.3F, 12, *contours,
                                    backend::RC_CONTOUR_TESS_WALL_EDGES), "contours");
    auto mesh = owned(backend::rcAllocPolyMesh(), backend::rcFreePolyMesh);
    require(backend::rcBuildPolyMesh(&context, *contours, 6, *mesh), "polygon mesh");
    require(mesh->npolys > 0 && mesh->nverts >= 3, "empty floor topology");
    std::uint64_t digest{};
    for (int vertex = 0; vertex < mesh->nverts * 3; ++vertex) digest = digest * 31 + mesh->verts[vertex];
    return {mesh->npolys, mesh->nverts, digest};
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
            && first.topology == second.topology && work.used() == before * 2, "deterministic pipeline/credit reuse");
    std::printf("backend-probe polygons=%d vertices=%d peak=%zu work-per-build=%llu allocations=%zu\n",
        first.polygons, first.vertices, memory.peak(), static_cast<unsigned long long>(before), upstream.allocations);
}
void ownership() {
    TrackingResource upA, upB;
    rgn::WorkBudget workA(workLimit), workB(workLimit);
    { RecastMemory a(4096, workA, upA), b(4096, workB, upB);
    void* fromA{};
    { RecastScope scope(a); fromA = backend::rcAlloc(64, backend::RC_ALLOC_PERM); }
    require(a.resident() > 64 && workA.used() == 64, "allocation accounting");
    { RecastScope scope(b);
      auto* fromB = backend::rcAlloc(32, backend::RC_ALLOC_TEMP);
      backend::rcFree(fromA);
      require(upA.live == 0 && b.resident() == upB.live && workB.used() == 32, "free used active rather than block owner");
      backend::rcFree(fromB);
    }
    require(upB.live == 0 && workA.used() == 64 && workB.used() == 32, "cleanup refunded work");
    { RecastScope scope(a); static_cast<void>(backend::rcAlloc(128, backend::RC_ALLOC_TEMP)); }
    // Intentional orphan simulates a raw allocation whose cleanup was bypassed.
    require(upA.live > 0, "orphan fixture failed");
    }
    require(upA.live == 0 && upB.live == 0, "owner did not reclaim orphan");
}
void aborts() {
    TrackingResource reference;
    rgn::WorkBudget ample(workLimit);
    std::size_t peak{};
    { RecastMemory memory(memoryLimit, ample, reference); pipeline(memory); peak = memory.peak(); }
    const auto needed = ample.used();
    for (std::size_t boundary = 0; boundary < reference.allocations; ++boundary) {
        TrackingResource upstream; upstream.successfulLimit = boundary;
        rgn::WorkBudget work(workLimit);
        bool refused{};
        { RecastMemory memory(memoryLimit, work, upstream);
          try { pipeline(memory); }
          catch (const std::bad_alloc&) { refused = memory.allocationFailed(); }
        }
        require(refused && upstream.live == 0, "allocation boundary leaked/reported success");
    }
    for (auto cap : {std::uint64_t{0}, std::uint64_t{1}, std::uint64_t{1024}, needed / 2, needed - 1}) {
        TrackingResource upstream;
        rgn::WorkBudget work(cap);
        bool refused{};
        { RecastMemory memory(memoryLimit, work, upstream);
          try { pipeline(memory); }
          catch (BackendStop reason) { refused = reason == BackendStop::workLimit; }
        }
        require(refused && upstream.live == 0 && work.used() <= cap && work.exhausted(), "work abort leaked/reported success");
    }
    for (auto cap : {std::size_t{0}, std::size_t{64}, std::size_t{1024}, peak - 1}) {
        TrackingResource upstream;
        rgn::WorkBudget work(workLimit);
        bool refused{};
        { RecastMemory memory(cap, work, upstream);
          try { pipeline(memory); }
          catch (const std::bad_alloc&) { refused = memory.exhausted(); }
        }
        require(refused && upstream.live == 0, "memory abort leaked/reported success");
    }
    TrackingResource failing; failing.refuse = true;
    rgn::WorkBudget work(workLimit);
    { RecastMemory memory(memoryLimit, work, failing);
      try { pipeline(memory); throw std::runtime_error("upstream allocation unexpectedly succeeded"); }
      catch (const std::bad_alloc&) { require(memory.allocationFailed() && !memory.exhausted(), "upstream/quota cause conflated"); }
    }
    require(failing.live == 0, "upstream failure leak");
}
void isolation() {
    TrackingResource upstream;
    rgn::WorkBudget work(workLimit);
    RecastMemory memory(memoryLimit, work, upstream);
    { RecastScope outer(memory);
      bool refused{};
      try { RecastScope nested(memory); }
      catch (BackendStop reason) { refused = reason == BackendStop::reentrant; }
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
            entered.count_down(); announced = true; release.wait();
            auto* pointer = backend::rcAlloc(32, backend::RC_ALLOC_TEMP);
            backend::rcFree(pointer);
            valid[index] = localWork.used() == 32 && parent.live == 0;
        } catch (...) { if (!announced) entered.count_down(); }
    };
    std::thread first(action, 0), second(action, 1);
    entered.wait(); release.count_down(); first.join(); second.join();
    require(valid[0] && valid[1], "thread scopes shared authority");
}
void contracts() {
    bool refused{};
    try { static_cast<void>(backend::rcAlloc(16, backend::RC_ALLOC_TEMP)); }
    catch (BackendStop reason) { refused = reason == BackendStop::unowned; }
    require(refused, "unowned allocation fell back to malloc");
    TrackingResource upstream;
    rgn::WorkBudget work(0);
    { RecastMemory memory(memoryLimit, work, upstream); RecastScope scope(memory);
      backend::rcContext context(false);
      constexpr float vertices[]{0,0,0, 0,0,1, 1,0,1}; constexpr int triangle[]{0,1,2}; unsigned char area{};
      refused = false;
      try { backend::rcMarkWalkableTriangles(&context, 45, vertices, 3, triangle, 1, &area); }
      catch (BackendStop reason) { refused = reason == BackendStop::workLimit; }
      require(refused && work.exhausted(), "native loop did not charge credits");
    }
    rgn::WorkBudget room(workLimit);
    { RecastMemory memory(memoryLimit, room, upstream); RecastScope scope(memory);
      refused = false;
      try { static_cast<void>(backend::rcAlloc(std::numeric_limits<std::size_t>::max(), backend::RC_ALLOC_TEMP)); }
      catch (BackendStop reason) { refused = reason == BackendStop::numericRange; }
      require(refused && upstream.live == 0, "allocation size overflow");
    }
}
} // namespace
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const std::array cases{std::pair{"generation", &generation}, std::pair{"ownership", &ownership},
        std::pair{"aborts", &aborts}, std::pair{"isolation", &isolation}, std::pair{"contracts", &contracts}};
    try {
        for (const auto& [name, test] : cases) if (std::string_view(argv[1]) == name) {
            test(); std::printf("PASS backend %s\n", name); return 0;
        }
        return 2;
    } catch (const std::exception& error) { std::fprintf(stderr, "%s\n", error.what()); return 1; }
      catch (BackendStop reason) { std::fprintf(stderr, "Unexpected backend stop %d\n", static_cast<int>(reason)); return 1; }
}
