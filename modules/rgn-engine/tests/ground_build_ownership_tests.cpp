#include <rgn/engine/streaming/ground/ground_navigation_stream.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <new>
#include <string>
#include <utility>

#include "ground_query_allocation.h"

namespace {
// Dedicated executable: replace ordinary C++ allocation only for the one armed failure.
bool failNextCppAllocation;
bool armed;
void* serializedData;
std::size_t queryAllocations;
std::size_t permanentAllocations;

void* trackQueryAllocation(std::size_t bytes, rgnGroundQueryAllocHint hint) {
    // Query allocator ABI: return raw storage reclaimed by trackQueryFree.
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc)
    void* memory = std::malloc(bytes);
    if (memory) {
        ++queryAllocations;
        if (hint == RGN_GROUND_QUERY_ALLOC_PERM)
            ++permanentAllocations;
        // With link generation disabled the first permanent allocation is serialized mesh data.
        // The allocator itself succeeds; the subsequent C++ owner allocation throws normally.
        if (!armed && hint == RGN_GROUND_QUERY_ALLOC_PERM) {
            armed = true;
            serializedData = memory;
            failNextCppAllocation = true;
        }
    }
    return memory;
}

void trackQueryFree(void* memory) {
    if (memory) {
        --queryAllocations;
        if (memory == serializedData)
            serializedData = nullptr;
        // Paired C deallocator for the query kernel storage above.
        // NOLINTNEXTLINE(cppcoreguidelines-no-malloc)
        std::free(memory);
    }
}
} // namespace

void* operator new(std::size_t bytes) {
    if (std::exchange(failNextCppAllocation, false))
        throw std::bad_alloc();
    // Isolated replacement scalar new: keep the paired malloc/free backend.
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc)
    if (void* memory = std::malloc(bytes == 0 ? 1 : bytes))
        return memory;
    throw std::bad_alloc();
}

void operator delete(void* memory) noexcept {
    // Matching deallocator for this executable's replacement scalar new.
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc)
    std::free(memory);
}

void operator delete(void* memory, std::size_t) noexcept {
    // Matching deallocator for this executable's replacement scalar new.
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc)
    std::free(memory);
}

int main() {
    using namespace rgn;
    const TriangleSoup floor(
        {{{0, 0, 0}, {8, 8, 0}, {0, 8, 0}}, {{0, 0, 0}, {8, 0, 0}, {8, 8, 0}}});
    constexpr Aabb bounds{{0, 0, -1}, {8, 8, 3}};
    GroundBuildSettings settings;
    settings.maximumGeneratedLinks = 0;
    GroundNavigationProvider provider;
    if (!provider.build(floor, bounds, settings))
        return EXIT_FAILURE;
    const auto polygons = provider.field().polygonCount;
    bool threw{};
    rgnGroundQueryAllocSetCustom(trackQueryAllocation, trackQueryFree);
    try {
        static_cast<void>(provider.build(floor, bounds, settings));
    } catch (const std::bad_alloc&) {
        threw = true;
    }
    failNextCppAllocation = false;
    const bool reclaimed = queryAllocations == 0 && serializedData == nullptr;
    // Keep a failing regression run leak-free too; this buffer is unowned only after the throw.
    if (threw && serializedData)
        rgnGroundQueryFree(serializedData);
    rgnGroundQueryAllocSetCustom(nullptr, nullptr);
    const bool preserved = provider.valid() && provider.field().polygonCount == polygons
                           && provider.findPath({1, 1, 0}, {7, 7, 0});
    if (!armed || !threw || !reclaimed || !preserved) {
        std::cerr << "Ground build allocation rollback: armed=" << armed << " threw=" << threw
                  << " reclaimed=" << reclaimed << " previous_mesh_preserved=" << preserved << '\n';
        return EXIT_FAILURE;
    }
    GroundNavigationStream stream;
    GroundStreamingSettings streaming;
    streaming.tileSize = 16;
    streaming.coarseCellScale = 1;
    streaming.asynchronousRefinement = false;
    if (!stream.synchronize(floor, bounds, settings, streaming))
        return EXIT_FAILURE;
    const auto previousRevision = stream.revision();
    const TriangleSoup raised(
        {{{0, 0, 0.5F}, {8, 8, 0.5F}, {0, 8, 0.5F}}, {{0, 0, 0.5F}, {8, 0, 0.5F}, {8, 8, 0.5F}}});
    armed = false;
    permanentAllocations = 0;
    queryAllocations = 0;
    rgnGroundQueryAllocSetCustom(trackQueryAllocation, trackQueryFree);
    const auto failed = stream.synchronize(raised, bounds, settings, streaming);
    failNextCppAllocation = false;
    rgnGroundQueryAllocSetCustom(nullptr, nullptr);
    if (!armed || failed.status != GroundStreamingStatus::buildFailed
        || failed.message.find("allocation-failure") == std::string::npos
        || permanentAllocations != 1 || queryAllocations != 0 || serializedData != nullptr
        || stream.revision() != previousRevision || !stream.findPath({1, 1, 0}, {7, 7, 0})) {
        std::cerr
            << "Ground streaming failure must describe the original attempt without rebuilding: "
            << failed.message << ", permanent allocations=" << permanentAllocations << '\n';
        return EXIT_FAILURE;
    }
    settings.maximumTriangles = 1;
    const auto budgeted = stream.synchronize(raised, bounds, settings, streaming);
    if (budgeted.status != GroundStreamingStatus::budgetExceeded
        || budgeted.message.find("geometry exceeds explicit triangle budget") == std::string::npos
        || stream.revision() != previousRevision) {
        std::cerr << "Ground streaming must retain the original tile budget cause: "
                  << budgeted.message << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
