#include <rgn/engine/streaming/ground/ground_navigation_stream.h>
#include <rgn/engine/streaming/ground/ground_navigation_stream_partition.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/build/ground_build_configuration.h>
#include <rgn/navigation/ground/build/ground_raster_frame.h>
#include <rgn/navigation/ground/build/ground_builder_mesh_detail_geometry.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/geometry_provider.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <limits>
#include <span>
#include <tuple>
#include <vector>

#include "ground_builder.h"
#include "ground_builder_allocation.h"

namespace {
namespace detail = rgnGroundBuildDetailGeometry;
bool require(bool value, const char* message) {
    if (!value)
        std::cerr << message << '\n';
    return value;
}

// Retained scalar oracle for the old spiral, only on small radii whose signed
// integer arithmetic is defined. The production implementation clips perimeters;
// this independent step-by-step walk protects ring priority and first-tie order.
std::uint16_t
legacyHeight(const detail::HeightPatchView& patch, int ix, int iz, float y, int radius) {
    auto height =
        patch.cells[static_cast<std::size_t>(ix)
                    + static_cast<std::size_t>(iz) * static_cast<std::size_t>(patch.width)];
    if (height != detail::unsetHeight)
        return height;
    int x = 1, z = 0, dx = 1, dz = 0, ringEnd = 8, nextRing = 16;
    float distance = std::numeric_limits<float>::max();
    const int side = radius * 2 + 1;
    for (int i = 0; i < side * side - 1; ++i) {
        const int nx = ix + x, nz = iz + z;
        if (nx >= 0 && nz >= 0 && nx < patch.width && nz < patch.depth) {
            const auto candidate =
                patch.cells[static_cast<std::size_t>(nx)
                            + static_cast<std::size_t>(nz) * static_cast<std::size_t>(patch.width)];
            if (candidate != detail::unsetHeight) {
                const float d = std::abs(static_cast<float>(candidate) - y);
                if (d < distance) {
                    height = candidate;
                    distance = d;
                }
            }
        }
        if (i + 1 == ringEnd) {
            if (height != detail::unsetHeight)
                break;
            ringEnd += nextRing;
            nextRing += 8;
        }
        if (x == z || (x < 0 && x == -z) || (x > 0 && x == 1 - z)) {
            const int old = dx;
            dx = -dz;
            dz = old;
        }
        x += dx;
        z += dz;
    }
    return height;
}

bool heightSamplingContracts() {
    bool ok = true;
    std::size_t samples{};
    for (int width : {1, 2, 3, 5})
        for (int depth : {1, 2, 4, 5})
            for (int origin : {-17, 0, 31})
                for (int seed = 0; seed < 12; ++seed) {
                    std::vector<std::uint16_t> cells(static_cast<std::size_t>(width * depth));
                    for (std::size_t i = 0; i < cells.size(); ++i)
                        cells[i] = seed == 0 || (i + static_cast<std::size_t>(seed)) % 3 == 0
                                       ? detail::unsetHeight
                                       : static_cast<std::uint16_t>(
                                             (i * 7 + static_cast<std::size_t>(seed)) % 9);
                    const detail::HeightPatchView patch{cells, origin, origin, width, depth};
                    for (int iz = 0; iz < depth; ++iz)
                        for (int ix = 0; ix < width; ++ix)
                            for (int radius : {0, 1, 2, 4, 6})
                                for (float y : {0.F, 3.5F, 7.F}) {
                                    const auto actual =
                                        detail::sampleHeight(patch,
                                                             static_cast<float>(origin + ix) + .25F,
                                                             y,
                                                             static_cast<float>(origin + iz) + .25F,
                                                             1,
                                                             1,
                                                             1,
                                                             radius);
                                    ok &= require(actual == legacyHeight(patch, ix, iz, y, radius),
                                                  "clipped height lookup preserves legacy "
                                                  "ring/vertical/tie order");
                                    ++samples;
                                }
                }
    const float tiny = std::numeric_limits<float>::denorm_min();
    const float infinity = std::numeric_limits<float>::infinity();
    ok &= require(detail::heightPatchCoordinate(4 * tiny, tiny, infinity, 0, 12) == 4
                      && detail::heightPatchCoordinate(0, tiny, infinity, 0, 12) == 0,
                  "reciprocal overflow preserves finite cell coordinates");
    for (int quarter = -1024; quarter <= 1024; ++quarter)
        for (int origin : {-17, 0, 31}) {
            const float position = static_cast<float>(quarter) * .25F;
            const int old =
                std::clamp(static_cast<int>(std::floor(position + .01F)) - origin, 0, 11);
            ok &= require(detail::heightPatchCoordinate(position, 1, 1, origin, 12) == old,
                          "ordinary biased-floor and edge projection remain unchanged");
        }
    ok &= require(detail::heightSearchRadius(1e30F, 3, 5) == 4
                      && detail::heightSearchRadius(0, 3, 5) == 1
                      && detail::heightSearchRadius(1e30F, 1, 1) == 0
                      && !detail::heightSearchRadius(infinity, 3, 5),
                  "search radius derives from actual patch geometry before conversion");
    const auto grid = detail::detailGridRange(-1.25F, 1.25F, 1);
    const auto boundary = detail::detailGridRange(-2147483648.F, -2147483648.F, 1);
    ok &= require(grid && grid->first == -2 && grid->last == 2 && boundary
                      && boundary->first == std::numeric_limits<int>::min()
                      && !detail::detailGridRange(0, 2147483648.F, 1)
                      && !detail::detailGridRange(0, 1, tiny) && !detail::detailGridRange(2, 1, 1)
                      && !detail::detailGridRange(0, 1, 0),
                  "sample-grid native endpoints are checked before casting");
    const detail::HeightPatchView missing{{}, 0, 0, 2, 2};
    ok &= require(!detail::sampleHeight(missing, 0, 0, 0, 1, 1, 1, 1),
                  "incomplete borrowed height storage refuses before access");
    std::cout << "height sampling: " << samples
              << " legacy comparisons, coordinate/range/refusal controls\n";
    return ok;
}

bool anisotropicHeightSampling() {
    bool ok = true;
    int built{}, refused{};
    for (float cell : {1.F, 1e-20F, 1e-38F, 1e-40F, std::numeric_limits<float>::denorm_min()})
        for (float sampling : {0.F, 6.F})
            for (auto partition : {rgn::GroundRegionPartitioning::watershed,
                                   rgn::GroundRegionPartitioning::monotone,
                                   rgn::GroundRegionPartitioning::layers}) {
                rgn::GroundBuildSettings settings;
                settings.cellSize = cell;
                settings.cellHeight = settings.agentHeight = 1;
                settings.agentRadius = settings.maximumClimb = 0;
                settings.maximumGeneratedLinks = settings.maximumInspectionCells = 0;
                settings.maximumEdgeLength = 0;
                settings.minimumRegionSize = settings.mergedRegionSize = 0;
                settings.detailSampleDistance = sampling;
                settings.regionPartitioning = partition;
                const rgn::TriangleSoup floor(std::vector<rgn::Triangle>{
                    {{0, 0, 1}, {12 * cell, 0, 1}, {12 * cell, 12 * cell, 1}},
                    {{0, 0, 1}, {12 * cell, 12 * cell, 1}, {0, 12 * cell, 1}}});
                rgn::GroundNavigationProvider provider;
                const auto result =
                    provider.build(floor, {{0, 0, 0}, {12 * cell, 12 * cell, 16}}, settings);
                ok &=
                    require(result && result.field.polygonCount > 0,
                            "independent finite horizontal/vertical cell scales remain buildable");
                ++built;
                settings.cellHeight = settings.agentHeight = cell;
                if (cell < 1e-38F) {
                    const auto previous = provider.field();
                    const auto impossible =
                        provider.build(floor, {{0, 0, 0}, {12 * cell, 12 * cell, 16}}, settings);
                    ok &= require(
                        impossible.status == rgn::GroundBuildStatus::invalidInput
                            && provider.valid() && provider.field().width == previous.width
                            && provider.field().depth == previous.depth
                            && provider.field().spanCount == previous.spanCount
                            && provider.field().polygonCount == previous.polygonCount,
                        "unrepresentable vertical spans retain typed refusal and old provider");
                    ++refused;
                }
            }
    std::cout << "anisotropic height sampling: " << built << " builds, " << refused
              << " vertical refusals\n";
    return ok;
}

int nativeAllocations{};
void* rejectNativeAllocation(std::size_t, rgnGroundBuildAllocHint) {
    ++nativeAllocations;
    return nullptr;
}
void freeNative(void* memory) {
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc): compatible with the existing default hook.
    std::free(memory);
}

class ObservedGeometry final : public rgn::GeometryProvider {
public:
    explicit ObservedGeometry(rgn::Vec3 translation = {})
        : triangles{{{{0, 0, 0}, {32, 32, 0}, {0, 32, 0}},
                     {{0, 0, 0}, {32, 0, 0}, {32, 32, 0}}}} {
        for (auto& triangle : triangles) {
            triangle.a = triangle.a + translation;
            triangle.b = triangle.b + translation;
            triangle.c = triangle.c + translation;
        }
    }
    mutable int captures{};
    bool empty{};
    bool bulk{};
    int mutation{};
    std::size_t nextGrant{};
    rgn::GroundBuildSettings* mutate{};
    rgn::GroundStreamingSettings* mutateStreaming{};
    std::array<rgn::Triangle, 2> triangles;
    void captured() const {
        ++captures;
        if (mutate != nullptr) {
            if (mutation == 0) {
                mutate->cellSize = 0;
                mutate->agentRadius = std::numeric_limits<float>::max();
            } else if (mutation == 1) {
                mutate->maximumCellCount = 1;
            } else if (mutation == 2) {
                mutate->cellSize = .5F;
                mutate->agentRadius = 2;
                mutate->minimumRegionSize = 9999;
            } else {
                mutate->maximumCellCount = nextGrant;
            }
        }
        if (mutateStreaming != nullptr) {
            mutateStreaming->tileSize = 64;
            mutateStreaming->coarseCellScale = 4;
            mutateStreaming->maximumTiles = 1;
        }
    }
    void forEachTriangle(const std::function<void(const rgn::Triangle&)>& visitor) const override {
        captured();
        if (!empty)
            for (const auto& triangle : triangles)
                visitor(triangle);
    }
    std::span<const rgn::Triangle> contiguousTriangles() const noexcept override {
        if (!bulk || empty)
            return {};
        captured();
        return triangles;
    }
};

rgn::GroundBuildSettings baseSettings() {
    rgn::GroundBuildSettings settings;
    settings.cellSize = 1;
    settings.cellHeight = 1;
    settings.maximumClimb = 0;
    settings.maximumJumpRise = 0;
    settings.maximumGeneratedLinks = 0;
    settings.minimumRegionSize = 0;
    settings.mergedRegionSize = 0;
    return settings;
}

std::vector<rgn::GroundBuildSettings> unsupportedSettings() {
    auto base = baseSettings();
    std::vector<rgn::GroundBuildSettings> result;
    const float huge = std::numeric_limits<float>::max();
    using Member = float rgn::GroundBuildSettings::*;
    for (Member member : {&rgn::GroundBuildSettings::agentRadius,
                          &rgn::GroundBuildSettings::agentHeight,
                          &rgn::GroundBuildSettings::maximumClimb,
                          &rgn::GroundBuildSettings::maximumEdgeLength}) {
        auto settings = base;
        settings.*member = huge;
        settings.maximumJumpRise = huge;
        result.push_back(settings);
        settings.*member = static_cast<float>(std::numeric_limits<int>::max());
        result.push_back(settings);
    }
    auto settings = base;
    settings.cellHeight = std::numeric_limits<float>::min();
    result.push_back(settings);
    settings = base;
    settings.cellSize = 2;
    settings.detailSampleDistance = huge;
    result.push_back(settings);
    settings = base;
    settings.cellHeight = 2;
    settings.detailSampleMaximumError = huge;
    result.push_back(settings);
    return result;
}

bool checkedSettings() {
    using namespace rgn::ground::build_detail;
    bool ok = true;
    for (const auto& settings : unsupportedSettings())
        ok &= require(!settings.valid() && !prepareBuildSettings(settings),
                      "unsupported derived settings must be refused before conversion");
    const float largest = std::nextafter(static_cast<float>(std::numeric_limits<int>::max()), 0.F);
    using Member = float rgn::GroundBuildSettings::*;
    for (Member member : {&rgn::GroundBuildSettings::agentRadius,
                          &rgn::GroundBuildSettings::agentHeight,
                          &rgn::GroundBuildSettings::maximumClimb,
                          &rgn::GroundBuildSettings::maximumEdgeLength}) {
        auto settings = baseSettings();
        settings.*member = largest;
        settings.maximumJumpRise = largest;
        ok &= require(settings.valid() && prepareBuildSettings(settings).has_value(),
                      "largest representable float index must not be clamped or rejected");
    }
    auto settings = baseSettings();
    for (int extent : {46340, 46341, 1000000000, std::numeric_limits<int>::max()}) {
        settings.minimumRegionSize = extent;
        settings.mergedRegionSize = extent;
        const auto prepared = prepareBuildSettings(settings);
        const auto expected = static_cast<std::int64_t>(extent) * static_cast<std::int64_t>(extent);
        ok &= require(settings.valid() && prepared && prepared->minimumRegionArea == expected
                          && prepared->mergedRegionArea == expected,
                      "complete public region extent domain must retain exact squared thresholds");
    }
    for (float cell : {.125F, .25F, 1.F, 2.F, 4.F}) {
        for (float height : {.25F, 1.5F, 2.F, 7.125F}) {
            for (float sample : {0.F, .5F, std::nextafter(.9F, 0.F), .9F, 6.F}) {
                settings = baseSettings();
                settings.cellSize = cell;
                settings.cellHeight = cell;
                settings.agentHeight = height;
                settings.agentRadius = height * .5F;
                settings.maximumClimb = height * .25F;
                settings.maximumJumpRise = height;
                settings.maximumEdgeLength = height * 2;
                settings.detailSampleDistance = sample;
                settings.detailSampleMaximumError = height;
                settings.minimumRegionSize = 3;
                settings.mergedRegionSize = 7;
                const auto q = prepareBuildSettings(settings);
                ok &= require(
                    q && q->walkableHeight == static_cast<int>(std::ceil(height / cell))
                        && q->walkableRadius == static_cast<int>(std::ceil((height * .5F) / cell))
                        && q->walkableClimb == static_cast<int>(std::floor((height * .25F) / cell))
                        && q->maximumEdgeLength == static_cast<int>((height * 2) / cell)
                        && q->minimumRegionArea == 9 && q->mergedRegionArea == 49
                        && q->detailSampleDistance == (sample < .9F ? 0.F : cell * sample)
                        && q->detailSampleMaximumError == cell * height,
                    "ordinary policy must retain every original arithmetic result");
            }
        }
    }
    return ok;
}

bool gridContracts() {
    using namespace rgn;
    bool ok = true;
    for (float scale : {.25F, 1.F, 4.F}) {
        for (float origin : {-17.125F, 0.F, 31.25F}) {
            for (float extent : {.125F, .49F, .5F, 1.49F, 1.5F, 17.25F, 64.F}) {
                auto settings = baseSettings();
                settings.cellSize = scale;
                const Aabb bounds{{origin * scale, -origin * scale, -scale},
                                  {(origin + extent) * scale, (5 - origin) * scale, scale}};
                const auto grid = ground::build_detail::prepareRasterGrid(bounds, settings);
                const float minimum[]{bounds.min.x, bounds.min.z, bounds.min.y};
                const float maximum[]{bounds.max.x, bounds.max.z, bounds.max.y};
                int width{}, depth{};
                rgnGroundBuildCalcGridSize(minimum, maximum, scale, &width, &depth);
                ok &= require((width > 0 && depth > 0)
                                  ? grid.status == GroundBuildStatus::success && grid.width == width
                                        && grid.depth == depth
                                  : grid.status == GroundBuildStatus::budgetExceeded,
                              "checked grid must preserve the old coverage primitive");
            }
        }
    }
    auto settings = baseSettings();
    settings.maximumCellCount = std::numeric_limits<std::size_t>::max();
    ok &=
        require(ground::build_detail::prepareRasterGrid({{0, 0, -1}, {32, 32, 3}}, settings).status
                    == GroundBuildStatus::success,
                "a large user quota remains supported for a representable actual grid");
    ok &= require(
        ground::build_detail::prepareRasterGrid({{0, 0, -1}, {50000, 50000, 3}}, settings).status
            == GroundBuildStatus::invalidInput,
        "cell product beyond native indices is unsupported even under a larger user quota");
    settings.maximumCellCount = 1;
    ok &=
        require(ground::build_detail::prepareRasterGrid({{0, 0, -1}, {32, 32, 3}}, settings).status
                    == GroundBuildStatus::budgetExceeded,
                "user cell quota keeps its typed budget refusal");
    return ok;
}

bool publicRefusalContracts() {
    using namespace rgn;
    const TriangleSoup floor(
        {{{0, 0, 0}, {32, 32, 0}, {0, 32, 0}}, {{0, 0, 0}, {32, 0, 0}, {32, 32, 0}}});
    const Aabb bounds{{0, 0, -1}, {32, 32, 4}};
    bool ok = true;
    for (auto mode : {GroundRegionPartitioning::watershed,
                      GroundRegionPartitioning::monotone,
                      GroundRegionPartitioning::layers}) {
        auto settings = baseSettings();
        settings.regionPartitioning = mode;
        GroundNavigationProvider provider;
        if (!require(static_cast<bool>(provider.build(floor, bounds, settings)), "control builds"))
            return false;
        const auto revision = provider.revision();
        const auto polygons = provider.field().polygonCount;
        for (auto unsupported : unsupportedSettings()) {
            unsupported.regionPartitioning = mode;
            ObservedGeometry geometry;
            nativeAllocations = 0;
            rgnGroundBuildAllocSetCustom(rejectNativeAllocation, freeNative);
            const auto result = provider.build(geometry, bounds, unsupported);
            rgnGroundBuildAllocSetCustom(nullptr, nullptr);
            ok &= require(result.status == GroundBuildStatus::invalidInput && nativeAllocations == 0
                              && geometry.captures == 0 && provider.revision() == revision
                              && provider.field().polygonCount == polygons,
                          "unsupported settings must refuse before geometry/native allocation and "
                          "preserve admission");
        }
        for (const bool budget : {false, true}) {
            settings.maximumCellCount = budget ? 1 : std::numeric_limits<std::size_t>::max();
            ObservedGeometry geometry;
            nativeAllocations = 0;
            rgnGroundBuildAllocSetCustom(rejectNativeAllocation, freeNative);
            const auto result = provider.build(geometry, {{0, 0, -1}, {50000, 50000, 4}}, settings);
            rgnGroundBuildAllocSetCustom(nullptr, nullptr);
            ok &= require(result.status
                                  == (budget ? GroundBuildStatus::budgetExceeded
                                             : GroundBuildStatus::invalidInput)
                              && geometry.captures == 1 && nativeAllocations == 0
                              && provider.revision() == revision,
                          "grid validation keeps capture order, typed refusal and admission");
        }
        ok &= require(static_cast<bool>(provider.findPath({8, 8, 0}, {24, 24, 0})),
                      "refusals must retain the original route");
    }
    return ok;
}
bool largeRegionContract() {
    using namespace rgn;
    const TriangleSoup floor(
        {{{0, 0, 0}, {32, 32, 0}, {0, 32, 0}}, {{0, 0, 0}, {32, 0, 0}, {32, 32, 0}}});
    const Aabb bounds{{0, 0, -1}, {32, 32, 4}};
    bool ok = true;
    for (auto mode : {GroundRegionPartitioning::watershed,
                      GroundRegionPartitioning::monotone,
                      GroundRegionPartitioning::layers}) {
        for (int extent : {46341, 1000000000, std::numeric_limits<int>::max()}) {
            auto settings = baseSettings();
            settings.regionPartitioning = mode;
            settings.minimumRegionSize = extent;
            GroundNavigationProvider provider;
            ok &= require(settings.valid()
                              && provider.build(floor, bounds, settings).status
                                     == GroundBuildStatus::emptySurface,
                          "large region minimum must apply its requested area instead of wrapping");
            settings.minimumRegionSize = 0;
            settings.mergedRegionSize = extent;
            ok &= require(
                settings.valid() && static_cast<bool>(provider.build(floor, bounds, settings))
                    && static_cast<bool>(provider.findPath({8, 8, 0}, {24, 24, 0})),
                "large merge threshold remains supported without an artificial policy cap");
        }
    }
    return ok;
}

bool frozenIntentContract() {
    using namespace rgn;
    bool ok = true;
    for (auto mode : {GroundRegionPartitioning::watershed,
                      GroundRegionPartitioning::monotone,
                      GroundRegionPartitioning::layers}) {
        auto request = baseSettings();
        request.regionPartitioning = mode;
        ObservedGeometry geometry;
        geometry.mutate = &request;
        GroundNavigationProvider provider;
        const auto result = provider.build(geometry, {{0, 0, -1}, {32, 32, 4}}, request);
        ok &= require(result && provider.valid() && geometry.captures == 1 && !request.valid(),
                      "geometry callback must not change the captured build intent");
        ok &= require(static_cast<bool>(provider.findPath({8, 8, 0}, {24, 24, 0})),
                      "captured intent must keep its original route");
        QueryOptions oversized;
        oversized.traversal.agentRadius = 2;
        ok &= require(provider.findPath({8, 8, 0}, {24, 24, 0}, oversized).status
                          == PathStatus::invalidRequest,
                      "published query policy must retain the same captured clearance");
    }
    return ok;
}

bool rasterPreparationContract() {
    using namespace rgn;
    using namespace rgn::ground::build_detail;
    bool ok = true;
    std::size_t checked{};
    for (float offset : {-65.F, 0.F, 5000.F})
        for (float cell : {.3F, .45F, .6F})
            for (float border : {0.F, 1.1F, 3.F})
                for (int coordinate = -2; coordinate <= 2; ++coordinate) {
                    auto settings = baseSettings();
                    settings.cellSize = cell;
                    const float minimum = offset + static_cast<float>(coordinate) * 16.25F;
                    const Aabb raw{{minimum - border, minimum - border, -1.075F},
                                   {minimum + 16.25F + border, minimum + 16.25F + border, 4.375F}};
                    const RasterFrame frame{offset + .125F, offset + .075F};
                    const auto prepared = prepareRasterBounds(raw, frame, settings);
                    ok &= require(prepared.status == GroundBuildStatus::success
                                      && prepared.bounds.contains(raw.min)
                                      && prepared.bounds.contains(raw.max)
                                      && prepared.bounds.min.z == raw.min.z
                                      && prepared.bounds.max.z == raw.max.z,
                                  "raster enclosure must preserve coverage and explicit vertical range");
                    const double width = std::ceil(static_cast<double>(prepared.bounds.size().x)
                                                   / static_cast<double>(cell));
                    const double depth = std::ceil(static_cast<double>(prepared.bounds.size().y)
                                                   / static_cast<double>(cell));
                    settings.maximumCellCount = static_cast<std::size_t>(width * depth);
                    ok &= require(prepareRasterBounds(raw, frame, settings).status == GroundBuildStatus::success,
                                  "exact enclosed cell grant must be sufficient");
                    --settings.maximumCellCount;
                    ok &= require(prepareRasterBounds(raw, frame, settings).status == GroundBuildStatus::budgetExceeded,
                                  "outward enclosure must consume the existing cell grant");
                    ++checked;
                }
    auto settings = baseSettings();
    settings.cellSize = .3F;
    ok &= require(prepareRasterBounds({{1e8F, 1e8F, -1}, {1e8F + 16, 1e8F + 16, 4}}, {}, settings).status
                      == GroundBuildStatus::invalidInput,
                  "unrepresentable raster precision must refuse without changing resolution");
    ok &= require(prepareRasterBounds({{0, 0, -1}, {.6F, 12, 4}}, {}, settings).status
                      == GroundBuildStatus::emptySurface,
                  "a raw two-cell grid must stay empty rather than acquire padding walkability");
    {
        ObservedGeometry geometry;
        GroundNavigationStream stream;
        GroundStreamingSettings policy;
        policy.tileSize = 16;
        policy.tileBorder = 2;
        policy.coarseCellScale = 1;
        auto emptySettings = baseSettings();
        emptySettings.cellSize = 10;
        emptySettings.maximumTriangles = 1;
        const Aabb bounds{{0, 0, -1}, {32, 32, 4}};
        const auto refused = stream.synchronize(geometry, bounds, emptySettings, policy);
        ok &= require(refused.status == GroundStreamingStatus::budgetExceeded && stream.revision() == 0,
                      "structurally empty tiles must still obey their source triangle quota");
        emptySettings.maximumTriangles = 2;
        const auto accepted = stream.synchronize(geometry, bounds, emptySettings, policy);
        ok &= require(accepted && accepted.activeTileCount == 0,
                      "empty tile admission is allowed only with the requested source grant");
    }
    for (bool bulk : {false, true}) {
        ObservedGeometry geometry;
        geometry.bulk = bulk;
        geometry.triangles[1] = {{17.6F, 7, 0}, {17.62F, 7, 0}, {17.6F, 7.02F, 0}};
        auto coarse = settings;
        coarse.cellSize *= 1.5F;
        GroundStreamingSettings policy;
        policy.tileSize = 16.25F;
        policy.tileBorder = 1.1F;
        policy.maximumInputTriangles = 2;
        const Aabb authority{{.125F, .075F, -1}, {31.875F, 31.875F, 4}};
        const RasterFrame frame{authority.min.x, authority.min.y};
        const auto captured = engine::ground_streaming_detail::partition(geometry, authority, policy,
                                                                         settings, coarse, frame);
        if (!captured || !captured.tiles.contains({0, 0}))
            return require(false, "resolution union fixture must capture its target tile");
        const auto& tile = captured.tiles.at({0, 0});
        ok &= require(tile.triangles.size() == 2 && tile.detailedTriangleCount == 1
                          && !geometry.triangles[1].bounds().intersects(tile.detailed.bounds)
                          && geometry.triangles[1].bounds().intersects(tile.initial.bounds),
                      "shared capture must include coarse-only geometry without a fine reference");
        geometry.triangles[1].a.z += .05F;
        const auto edited = engine::ground_streaming_detail::partition(geometry, authority, policy,
                                                                       settings, coarse, frame);
        ok &= require(edited && edited.tiles.at({0, 0}).fingerprint == tile.fingerprint,
                      "coarse-only edits must not invalidate a detailed tile");
        policy.maximumTriangleReferences = captured.triangleReferenceCount;
        ok &= require(static_cast<bool>(engine::ground_streaming_detail::partition(
                          geometry, authority, policy, settings, coarse, frame)),
                      "broad-phase halo must not consume uncaptured triangle references");
        --policy.maximumTriangleReferences;
        ok &= require(engine::ground_streaming_detail::partition(geometry, authority, policy,
                         settings, coarse, frame).status == GroundStreamingStatus::budgetExceeded,
                      "capture union must refuse an insufficient reference grant");
    }
    {
        ObservedGeometry geometry;
        geometry.triangles[1] = {{-1.35F, 17.58F, 0}, {-1.34F, 17.58F, 0}, {-1.35F, 17.59F, 0}};
        auto coarse = settings;
        coarse.cellSize *= 1.5F;
        GroundStreamingSettings policy;
        policy.tileSize = 16.25F;
        policy.tileBorder = 1.1F;
        const auto captured = engine::ground_streaming_detail::partition(
            geometry, {{-16, -16, -1}, {48, 48, 4}}, policy, settings, coarse, {.125F, .075F});
        ok &= require(captured && captured.tiles.at({0, 0}).triangles.size() == 1,
                      "capture union must not retain a triangle outside both resolutions");
    }
    std::cout << "stream_raster_preparation_cases=" << checked << '\n';
    return ok;
}

bool planarStreamFrameContract() {
    using namespace rgn;
    const auto vertices = [](const GroundNavigationStream& stream) {
        std::vector<Vec3> points;
        for (const auto& polygon : stream.debugSnapshot().polygons)
            for (std::size_t i = 0; i < polygon.vertexCount; ++i)
                points.push_back(polygon.vertices[i]);
        std::ranges::sort(points, [](Vec3 a, Vec3 b) {
            return std::tie(a.x, a.y, a.z) < std::tie(b.x, b.y, b.z);
        });
        return points;
    };
    const auto onFrame = [&](const GroundNavigationStream& stream, Vec3 origin, float step) {
        const auto points = vertices(stream);
        return !points.empty() && std::ranges::all_of(points, [&](Vec3 point) {
            const auto onAxis = [&](float value, float base) {
                const double index = (static_cast<double>(value) - static_cast<double>(base))
                                     / static_cast<double>(step);
                // Reconstruction/cancellation error scales with world coordinates, not
                // only the small relative index. A native -64.275 sample was exactly
                // the nearest global float yet failed the old quotient-only oracle.
                // This is floating arithmetic error, not a spatial admission margin.
                const double error = 16 * static_cast<double>(std::numeric_limits<float>::epsilon())
                                     * std::max({1.0, std::abs(index),
                                                 std::abs(static_cast<double>(base)
                                                          / static_cast<double>(step))});
                return std::abs(index - std::round(index)) <= error;
            };
            return onAxis(point.x, origin.x) && onAxis(point.y, origin.y);
        });
    };
    bool ok = true;
    std::size_t checked{};
    for (auto mode : {GroundRegionPartitioning::watershed,
                      GroundRegionPartitioning::monotone,
                      GroundRegionPartitioning::layers}) {
        for (float scale : {1.F, 1.5F, 2.F, 1e9F}) {
            for (float offset : {0.F, -65.F}) {
                for (bool bulk : {false, true}) {
                    const Vec3 translation{offset, offset, 0};
                    ObservedGeometry geometry(translation);
                    geometry.bulk = bulk;
                    auto build = baseSettings();
                    build.cellSize = .3F;
                    build.cellHeight = .2F;
                    build.regionPartitioning = mode;
                    GroundStreamingSettings policy;
                    policy.tileSize = 16.25F;
                    policy.tileBorder = 1.1F;
                    policy.coarseCellScale = scale;
                    policy.asynchronousRefinement = false;
                    policy.maximumTiles = 4;
                    policy.maximumInputTriangles = 2;
                    policy.maximumTriangleReferences = 8;
                    const Aabb bounds{translation + Vec3{.125F, .075F, -1},
                                      translation + Vec3{31.875F, 31.875F, 4}};
                    GroundNavigationStream stream, refusedFirst;
                    auto limited = build;
                    limited.maximumCellCount = 1;
                    Aabb anotherOrigin = bounds;
                    anotherOrigin.min.x += .1F;
                    anotherOrigin.min.y += .1F;
                    const auto refused = refusedFirst.synchronize(geometry, anotherOrigin, limited, policy);
                    const auto cold = stream.synchronize(geometry, bounds, build, policy);
                    const auto accepted = refusedFirst.synchronize(geometry, bounds, build, policy);
                    if (!cold || !accepted || refused.status != GroundStreamingStatus::budgetExceeded
                        || vertices(stream) != vertices(refusedFirst))
                        std::cerr << "frame baseline mode=" << static_cast<int>(mode)
                                  << " scale=" << scale << " offset=" << offset << " bulk=" << bulk
                                  << " cold=" << static_cast<int>(cold.status)
                                  << " accepted=" << static_cast<int>(accepted.status)
                                  << " refused=" << static_cast<int>(refused.status) << '\n';
                    ok &= require(cold && accepted && refused.status == GroundStreamingStatus::budgetExceeded
                                      && vertices(stream) == vertices(refusedFirst),
                                  "first raster refusal must not retain a frame or generation");
                    ok &= require(onFrame(stream, bounds.min, build.cellSize)
                                      && stream.lastRefinementStatus() == GroundStreamingStatus::success
                                      && stream.state().coarseTileCount == 0,
                                  "all stream resolutions must refine onto the accepted planar frame");
                    GroundNavigationStream emptyFirst;
                    geometry.empty = true;
                    const auto empty = emptyFirst.synchronize(geometry, bounds, build, policy);
                    geometry.empty = false;
                    const auto populated = emptyFirst.synchronize(geometry, anotherOrigin, build, policy);
                    ok &= require(empty && empty.activeTileCount == 0 && populated
                                      && onFrame(emptyFirst, bounds.min, build.cellSize),
                                  "a successful empty publication must retain its accepted planar frame");
                    Aabb patch = bounds;
                    patch.min.x += .1F;
                    patch.min.y += .1F;
                    patch.max.x = translation.x + 16;
                    patch.max.y = translation.y + 16;
                    geometry.triangles.front().a.z += .05F;
                    const auto changed = stream.synchronize(geometry, patch, build, policy);
                    ok &= require(changed && changed.rebuiltTileCount == 1
                                      && changed.activeTileCount == cold.activeTileCount
                                      && onFrame(stream, bounds.min, build.cellSize),
                                  "partial capture must retain the original planar raster frame");
                    const auto revision = stream.revision();
                    const auto warm = stream.synchronize(geometry, patch, build, policy);
                    ok &= require(warm && warm.rebuiltTileCount == 0 && warm.unchangedTileCount == 1
                                      && stream.revision() == revision,
                                  "a retained planar frame must preserve a warm partial snapshot");
                    ++checked;
                }
            }
        }
    }
    std::cout << "stream_planar_frame_cases=" << checked << '\n';
    return ok;
}

bool streamBoundsIdentityContract() {
    using namespace rgn;
    const auto sameRoute = [](const PathResult& a, const PathResult& b) {
        return a && b && a.status == b.status && a.path.length == b.path.length
               && std::ranges::equal(a.path.points, b.path.points, [](const auto& x, const auto& y) {
                      return x.position == y.position;
                  });
    };
    bool ok = true;
    std::size_t changedCases{}, partialCases{};
    for (const auto mode : {GroundRegionPartitioning::watershed,
                            GroundRegionPartitioning::monotone,
                            GroundRegionPartitioning::layers}) {
        for (float scale : {1.F, 1.5F}) {
            for (float offset : {0.F, -64.F}) {
                for (bool bulk : {false, true}) {
                    const Vec3 translation{offset, offset, 0};
                    ObservedGeometry geometry(translation);
                    geometry.bulk = bulk;
                    auto settings = baseSettings();
                    settings.cellSize = .5F;
                    settings.cellHeight = .2F;
                    settings.regionPartitioning = mode;
                    GroundStreamingSettings policy;
                    policy.tileSize = 16;
                    policy.tileBorder = 2;
                    policy.coarseCellScale = scale;
                    policy.asynchronousRefinement = false;
                    const Aabb original{translation + Vec3{0, 0, -1},
                                        translation + Vec3{32, 32, 4}};
                    const Vec3 from = translation + Vec3{4, 4, 0};
                    const Vec3 to = translation + Vec3{12, 12, 0};
                    for (int change = 0; change < 3; ++change) {
                        Aabb changed = original;
                        if (change != 1)
                            changed.min.z -= .075F;
                        if (change != 0)
                            changed.max.z += .375F;
                        GroundNavigationStream stream, fresh;
                        const auto initial = stream.synchronize(geometry, original, settings, policy);
                        const auto previous = stream.findPath(from, to);
                        const auto expected = fresh.synchronize(geometry, changed, settings, policy);
                        ok &= require(initial && expected && previous && fresh.findPath(from, to),
                                      "bounds identity baseline must be available");
                        auto limited = settings;
                        limited.maximumCellCount = 1;
                        const auto revision = stream.revision();
                        const auto refused = stream.synchronize(geometry, changed, limited, policy);
                        ok &= require(refused.status == GroundStreamingStatus::budgetExceeded
                                          && stream.revision() == revision
                                          && sameRoute(previous, stream.findPath(from, to)),
                                      "bounds change refusal must retain the admitted generation");
                        const auto rebuilt = stream.synchronize(geometry, changed, settings, policy);
                        ok &= require(rebuilt && rebuilt.rebuiltTileCount == initial.rebuiltTileCount
                                          && rebuilt.unchangedTileCount == 0
                                          && rebuilt.revision > revision,
                                      "changed raster bounds must invalidate cached tile identity");
                        ok &= require(stream.bounds().min == fresh.bounds().min
                                          && stream.bounds().max == fresh.bounds().max
                                          && sameRoute(stream.findPath(from, to), fresh.findPath(from, to))
                                          && sameRoute(stream.findPath(to, from), fresh.findPath(to, from)),
                                      "changed bounds must match a freshly built stream in both directions");
                        if (change != 1)
                            ok &= require(!sameRoute(previous, fresh.findPath(from, to)),
                                          "lower-bound fixture must actually change raster projection");
                        const auto admitted = stream.revision();
                        const auto warm = stream.synchronize(geometry, changed, settings, policy);
                        ok &= require(warm && warm.rebuiltTileCount == 0
                                          && warm.unchangedTileCount == rebuilt.rebuiltTileCount
                                          && stream.revision() == admitted
                                          && warm.publicationNanoseconds == 0,
                                      "identical bounds must preserve the warm graph and revision");
                        ++changedCases;
                    }
                    GroundNavigationStream partial, local;
                    const Vec3 farFrom = translation + Vec3{20, 20, 0};
                    const Vec3 farTo = translation + Vec3{28, 28, 0};
                    const auto initial = partial.synchronize(geometry, original, settings, policy);
                    const auto previousFar = partial.findPath(farFrom, farTo);
                    Aabb patch = original;
                    patch.max.x -= 16;
                    patch.max.y -= 16;
                    patch.min.z -= .075F;
                    const auto expected = local.synchronize(geometry, patch, settings, policy);
                    const auto replaced = partial.synchronize(geometry, patch, settings, policy);
                    ok &= require(initial && expected && replaced && replaced.rebuiltTileCount == 1
                                      && replaced.removedTileCount == 0
                                      && replaced.activeTileCount == initial.activeTileCount
                                      && sameRoute(partial.findPath(from, to), local.findPath(from, to))
                                      && sameRoute(previousFar, partial.findPath(farFrom, farTo)),
                                  "partial bounds change must replace only the authoritative tile");
                    const auto revision = partial.revision();
                    const auto warm = partial.synchronize(geometry, patch, settings, policy);
                    ok &= require(warm && warm.rebuiltTileCount == 0 && warm.unchangedTileCount == 1
                                      && partial.revision() == revision,
                                  "partial warm bounds must preserve unrelated retained tiles");
                    ++partialCases;
                }
            }
        }
    }
    std::cout << "stream_bounds_cases=" << changedCases << '\n';
    std::cout << "stream_partial_bounds_cases=" << partialCases << '\n';
    return ok;
}

bool frozenStreamIntentContract() {
    using namespace rgn;
    bool ok = true;
    std::size_t checked{};
    for (auto mode : {GroundRegionPartitioning::watershed,
                      GroundRegionPartitioning::monotone,
                      GroundRegionPartitioning::layers}) {
        for (float coarseScale : {1.F, 1.5F}) {
            for (float offset : {0.F, 5000.F}) {
                const Vec3 translation{offset, offset, 0};
                const Aabb bounds{translation + Vec3{0, 0, -1},
                                  translation + Vec3{32, 32, 4}};
                auto initial = baseSettings();
                initial.regionPartitioning = mode;
                GroundStreamingSettings policy;
                policy.tileSize = 16;
                policy.tileBorder = 2;
                policy.coarseCellScale = coarseScale;
                policy.asynchronousRefinement = false;
                GroundNavigationStream reference;
                ObservedGeometry ordinary(translation);
                const auto baseline = reference.synchronize(ordinary, bounds, initial, policy);
                const Vec3 from = translation + Vec3{8, 8, 0};
                const Vec3 to = translation + Vec3{24, 24, 0};
                const auto expected = reference.findPath(from, to);
                ok &= require(baseline && expected, "stream intent baseline must be available");
                for (bool bulk : {false, true}) {
                    for (int mutation = 0; mutation < 3; ++mutation) {
                        auto request = initial;
                        auto streaming = policy;
                        ObservedGeometry geometry(translation);
                        geometry.bulk = bulk;
                        geometry.mutation = mutation;
                        geometry.mutate = &request;
                        geometry.mutateStreaming = &streaming;
                        GroundNavigationStream stream;
                        const auto built = stream.synchronize(geometry, bounds, request, streaming);
                        const auto actual = stream.findPath(from, to);
                        ok &= require(built && stream.valid() && geometry.captures == 1
                                          && stream.pendingRefinementCount() == 0
                                          && stream.lastRefinementStatus()
                                                 == GroundStreamingStatus::success,
                                      "stream geometry callbacks must not change captured intent");
                        ok &= require(actual.status == expected.status
                                          && actual.path.length == expected.path.length
                                          && actual.path.cost == expected.path.cost
                                          && std::ranges::equal(
                                              actual.path.points,
                                              expected.path.points,
                                              [](const auto& a, const auto& b) {
                                                  return a.position == b.position;
                                              })
                                          && stream.field().polygonCount
                                                 == reference.field().polygonCount,
                                      "stream publication must retain its captured route and mesh");
                        ok &= require(streaming.maximumTiles == 1
                                          && (mutation != 0 || request.cellSize == 0),
                                      "capturing intent must not restore the caller's changes");
                        if (mutation == 0) {
                            const auto revision = stream.revision();
                            const auto refused =
                                stream.synchronize(geometry, bounds, request, streaming);
                            ok &= require(!refused && geometry.captures == 1
                                              && stream.revision() == revision,
                                          "next invalid request refuses before callback/publication");
                        }
                        ++checked;
                    }
                    // A callback may also raise a grant. It cannot renew the in-flight request;
                    // the explicit next call can consume the changed caller policy normally.
                    auto limited = initial;
                    limited.maximumCellCount = 1;
                    ObservedGeometry renewal(translation);
                    renewal.bulk = bulk;
                    renewal.mutation = 3;
                    renewal.nextGrant = initial.maximumCellCount;
                    renewal.mutate = &limited;
                    const auto revision = reference.revision();
                    const auto refused = reference.synchronize(renewal, bounds, limited, policy);
                    ok &= require(refused.status == GroundStreamingStatus::budgetExceeded
                                      && reference.revision() == revision
                                      && reference.findPath(from, to).path.length
                                             == expected.path.length
                                      && renewal.captures == 1,
                                  "callback cannot renew grant or replace the admitted generation");
                    const auto requested = reference.synchronize(renewal, bounds, limited, policy);
                    ok &= require(requested && renewal.captures == 2,
                                  "changed grant is usable only by an explicit subsequent request");
                }
            }
        }
    }
    std::cout << "stream_intent_cases=" << checked << '\n';
    std::cout << "stream_grant_cases=24\n";
    return ok;
}
} // namespace

int main() {
    bool ok = checkedSettings();
    ok &= heightSamplingContracts();
    ok &= anisotropicHeightSampling();
    ok &= gridContracts();
    ok &= publicRefusalContracts();
    ok &= frozenIntentContract();
    ok &= frozenStreamIntentContract();
    ok &= streamBoundsIdentityContract();
    ok &= planarStreamFrameContract();
    ok &= rasterPreparationContract();
    ok &= largeRegionContract();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
