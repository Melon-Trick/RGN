#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

#include "ground_builder.h"
#include "ground_builder_allocation.h"
#include "ground_builder_erosion.h"

namespace {
std::size_t requestedBytes{};
bool refuseAllocation{};
int outstanding{};

void* allocateScratch(std::size_t bytes, rgnGroundBuildAllocHint hint) {
    requestedBytes = bytes;
    if (refuseAllocation || hint != RGN_GROUND_BUILD_ALLOC_TEMP)
        return nullptr;
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc): exercise the existing C-compatible hook pair.
    void* result = std::malloc(bytes);
    outstanding += result != nullptr ? 1 : 0;
    return result;
}

void freeScratch(void* memory) {
    outstanding -= memory != nullptr ? 1 : 0;
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc): matches allocateScratch, including null.
    std::free(memory);
}

bool require(bool value, const char* message) {
    if (!value)
        std::cerr << message << '\n';
    return value;
}

bool makeField(rgnGroundBuildCompactHeightfield& field, int width, int height) {
    field.width = width;
    field.height = height;
    field.spanCount = width * height;
    const auto size = static_cast<std::size_t>(field.spanCount);
    field.cells = static_cast<rgnGroundBuildCompactCell*>(
        rgnGroundBuildAlloc(size * sizeof(rgnGroundBuildCompactCell), RGN_GROUND_BUILD_ALLOC_PERM));
    field.spans = static_cast<rgnGroundBuildCompactSpan*>(
        rgnGroundBuildAlloc(size * sizeof(rgnGroundBuildCompactSpan), RGN_GROUND_BUILD_ALLOC_PERM));
    field.areas =
        static_cast<unsigned char*>(rgnGroundBuildAlloc(size, RGN_GROUND_BUILD_ALLOC_PERM));
    if (field.cells == nullptr || field.spans == nullptr || field.areas == nullptr)
        return false;
    for (int z = 0; z < height; ++z) {
        for (int x = 0; x < width; ++x) {
            const int i = x + z * width;
            field.cells[i] = {};
            field.cells[i].index = static_cast<unsigned>(i) & 0x00ffffffU;
            field.cells[i].count = 1;
            field.spans[i] = {};
            field.areas[i] = RGN_GROUND_BUILD_WALKABLE_AREA;
            for (int direction = 0; direction < 4; ++direction) {
                const int nx = x + rgnGroundBuildGetDirOffsetX(direction);
                const int nz = z + rgnGroundBuildGetDirOffsetZ(direction);
                const bool inside = nx >= 0 && nz >= 0 && nx < width && nz < height;
                rgnGroundBuildSetCon(
                    field.spans[i], direction, inside ? 0 : RGN_GROUND_BUILD_NOT_CONNECTED);
            }
        }
    }
    return true;
}

bool maskAndAllocationContracts() {
    bool ok = true;
    for (const auto dimensions : {std::array{17, 21}, std::array{21, 17}, std::array{5, 7}}) {
        for (int radius : {0,
                           1,
                           2,
                           3,
                           127,
                           128,
                           129,
                           255,
                           256,
                           32767,
                           32768,
                           65536,
                           std::numeric_limits<int>::max()}) {
            rgnGroundBuildCompactHeightfield field;
            if (!require(makeField(field, dimensions[0], dimensions[1]), "fixture allocation"))
                return false;
            const auto size = static_cast<std::size_t>(field.spanCount);
            const auto threshold = static_cast<std::uint64_t>(radius) * 2;
            const std::size_t width = threshold <= std::numeric_limits<std::uint8_t>::max()    ? 1
                                      : threshold <= std::numeric_limits<std::uint16_t>::max() ? 2
                                                                                               : 4;
            rgnGroundBuildContext context(false);
            for (const bool refuse : {true, false}) {
                std::fill_n(field.areas, size, RGN_GROUND_BUILD_WALKABLE_AREA);
                refuseAllocation = refuse;
                requestedBytes = 0;
                rgnGroundBuildAllocSetCustom(allocateScratch, freeScratch);
                const bool result = rgnGroundBuildErodeWalkableArea(&context, radius, field);
                rgnGroundBuildAllocSetCustom(nullptr, nullptr);
                ok &= require(result != refuse && outstanding == 0, "scratch refusal/lifetime");
                ok &= require(requestedBytes == size * width, "minimal lossless scratch width");
                for (int z = 0; z < field.height; ++z) {
                    for (int x = 0; x < field.width; ++x) {
                        const int distance =
                            std::min({x, z, field.width - 1 - x, field.height - 1 - z});
                        const bool expected = refuse || distance >= radius;
                        const bool present =
                            field.areas[x + z * field.width] != RGN_GROUND_BUILD_NULL_AREA;
                        if (present != expected) {
                            std::cerr << "mask radius=" << radius << " refused=" << refuse
                                      << " x=" << x << " z=" << z << '\n';
                            ok = false;
                            break;
                        }
                    }
                }
            }
        }
    }
    return ok;
}

template <rgnGroundBuildErosion::DistanceStorage Distance>
std::vector<unsigned char> erodedMask(int radius, int pattern) {
    rgnGroundBuildCompactHeightfield field;
    if (!makeField(field, 17, 21))
        return {};
    for (int z = 0; z < field.height; ++z) {
        for (int x = 0; x < field.width; ++x) {
            if ((x * 13 + z * 7 + pattern) % 23 < pattern % 5)
                field.areas[x + z * field.width] = RGN_GROUND_BUILD_NULL_AREA;
        }
    }
    rgnGroundBuildContext context(false);
    if (!rgnGroundBuildErosion::erode(&context, static_cast<Distance>(radius * 2), field))
        return {};
    return {field.areas, field.areas + field.spanCount};
}

bool interchangeableStorageContracts() {
    static_assert(!rgnGroundBuildErosion::DistanceStorage<bool>);
    static_assert(!rgnGroundBuildErosion::DistanceStorage<int>);
    static_assert(!rgnGroundBuildErosion::DistanceStorage<float>);
    bool ok = true;
    for (int pattern = 0; pattern < 16; ++pattern) {
        for (int radius = 0; radius < 6; ++radius) {
            const auto compact = erodedMask<std::uint8_t>(radius, pattern);
            const auto medium = erodedMask<std::uint16_t>(radius, pattern);
            const auto wide = erodedMask<std::uint32_t>(radius, pattern);
            ok &= require(compact.size() == std::size_t{17} * 21 && compact == medium
                              && compact == wide,
                          "storage implementations must preserve masks with holes");
        }
    }
    return ok;
}

rgn::TriangleSoup floorGeometry(float size, float scale) {
    const float edge = size * scale;
    return rgn::TriangleSoup(
        {{{0, 0, 0}, {edge, edge, 0}, {0, edge, 0}}, {{0, 0, 0}, {edge, 0, 0}, {edge, edge, 0}}});
}

rgn::GroundBuildSettings settingsFor(float scale, rgn::GroundRegionPartitioning partition) {
    rgn::GroundBuildSettings settings;
    settings.cellSize = scale;
    settings.cellHeight = .2F * scale;
    settings.agentHeight = 1.6F * scale;
    settings.maximumClimb = .6F * scale;
    settings.maximumJumpRise = settings.maximumClimb;
    settings.maximumGeneratedLinks = 0;
    settings.minimumRegionSize = 0;
    settings.mergedRegionSize = 0;
    settings.regionPartitioning = partition;
    return settings;
}

bool publicReplacementContracts() {
    using namespace rgn;
    bool ok = true;
    for (float scale : {.25F, 1.0F, 4.0F}) {
        for (auto partition : {GroundRegionPartitioning::watershed,
                               GroundRegionPartitioning::monotone,
                               GroundRegionPartitioning::layers}) {
            const auto floor = floorGeometry(32, scale);
            const Aabb bounds{{0, 0, -scale}, {32 * scale, 32 * scale, 3 * scale}};
            auto settings = settingsFor(scale, partition);
            GroundNavigationProvider provider;
            settings.agentRadius = scale;
            ok &= require(static_cast<bool>(provider.build(floor, bounds, settings)),
                          "ordinary radius builds");
            const auto revision = provider.revision();
            const auto polygons = provider.field().polygonCount;
            for (int radius : {127, 128, 129, 255, 256, 32768}) {
                settings.agentRadius = static_cast<float>(radius) * scale;
                const auto result = provider.build(floor, bounds, settings);
                ok &= require(settings.valid() && result.status == GroundBuildStatus::emptySurface,
                              "large radius must not wrap into a smaller clearance");
                ok &= require(provider.valid() && provider.revision() == revision
                                  && provider.field().polygonCount == polygons,
                              "failed erosion must retain the admitted generation");
            }
        }
    }
    return ok;
}

bool feasibleLargeRadiusContracts() {
    using namespace rgn;
    bool ok = true;
    const auto floor = floorGeometry(512, 1);
    const Aabb bounds{{0, 0, -1}, {512, 512, 3}};
    for (int radius : {127, 128, 129}) {
        auto settings = settingsFor(1, GroundRegionPartitioning::watershed);
        settings.agentRadius = static_cast<float>(radius);
        settings.maximumCellCount = std::size_t{512} * 512;
        GroundNavigationProvider provider;
        ok &= require(static_cast<bool>(provider.build(floor, bounds, settings)),
                      "large feasible radius must remain supported");
        const auto snapshot = provider.debugSnapshot();
        ok &= require(!snapshot.polygons.empty(), "large radius retains a central surface");
        for (const auto& polygon : snapshot.polygons) {
            for (std::size_t i = 0; i < polygon.vertexCount; ++i) {
                const auto p = polygon.vertices[i];
                ok &= require(p.x >= settings.agentRadius && p.y >= settings.agentRadius
                                  && p.x <= 512 - settings.agentRadius
                                  && p.y <= 512 - settings.agentRadius,
                              "large feasible radius excludes the boundary envelope");
            }
        }
        ok &= require(static_cast<bool>(provider.findPath({220, 256, 0}, {292, 256, 0})),
                      "large radius central route");
    }
    return ok;
}
} // namespace

int main() {
    bool ok = maskAndAllocationContracts();
    ok &= interchangeableStorageContracts();
    ok &= publicReplacementContracts();
    ok &= feasibleLargeRadiusContracts();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
