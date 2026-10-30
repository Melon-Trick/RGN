#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

#include "ground_builder.h"
#include "ground_builder_allocation.h"
#include "ground_builder_rasterization_contract.h"

namespace {
bool require(bool value, const char* message) {
    if (!value)
        std::cerr << message << '\n';
    return value;
}

bool encoding() {
    using rgnGroundBuildRasterizationDetail::prepareSpan;
    bool ok = true;
    std::size_t cases{};
    for (float step : {.25F, 1.F, 4.F}) {
        for (int voxel = 0; voxel < RGN_GROUND_BUILD_SPAN_MAX_HEIGHT; ++voxel) {
            for (float fraction : {0.F, .25F, .75F}) {
                const float lower = (static_cast<float>(voxel) + fraction) * step;
                const float upper =
                    std::min(lower + .25F * step,
                             static_cast<float>(RGN_GROUND_BUILD_SPAN_MAX_HEIGHT) * step);
                const auto result = prepareSpan(lower, upper, 1 / step);
                const int oldMinimum = static_cast<int>(std::floor(lower / step));
                const int oldMaximum =
                    std::max(static_cast<int>(std::ceil(upper / step)), oldMinimum + 1);
                ok &= require(result && result->minimum == oldMinimum
                                  && result->maximum == oldMaximum,
                              "encodable spans must retain conservative rounding and thickness");
                ++cases;
            }
        }
        for (float value : {8191.F, 8192.F, 10000.F, 1.0e10F})
            ok &= require(!prepareSpan(value * step, value * step, 1 / step),
                          "non-encodable elevation must refuse instead of saturating");
    }
    for (float value :
         {std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(), -1.F})
        ok &= require(!prepareSpan(value, value, 1), "invalid scalar span must refuse");
    ok &= require(!prepareSpan(0, 1, 0) && !prepareSpan(2, 1, 1)
                      && !prepareSpan(1, 2, std::numeric_limits<float>::max()),
                  "invalid scale/order and multiplication overflow must refuse before casting");
    std::cout << "span encoding comparisons: " << cases << '\n';
    return ok;
}

struct Field {
    rgnGroundBuildContext context{false};
    rgnGroundBuildHeightfield value;
    float step, origin;
    bool ready{};
    Field(float scale, float base) : step(scale), origin(base) {
        const float minimum[]{-16 * step, origin, 31 * step};
        const float maximum[]{-12 * step, origin + 2.0e10F * step, 35 * step};
        ready =
            rgnGroundBuildCreateHeightfield(&context, value, 4, 4, minimum, maximum, step, step);
    }
    [[nodiscard]] int spans() const {
        int count{};
        for (int i = 0; i < 16; ++i)
            for (const auto* span = value.spans[i]; span; span = span->next)
                ++count;
        return count;
    }
};

rgnGroundBuildRasterizationStatus
raster(Field& field, float elevation, int mode, unsigned char area) {
    const float x = -16 * field.step, z = 31 * field.step;
    const float y = field.origin + elevation * field.step;
    const float width = 4 * field.step;
    const float vertices[]{x, y, z, x + width, y, z, x + width, y, z + width, x, y, z + width};
    const int indices[]{0, 1, 2, 0, 2, 3};
    const unsigned short shortIndices[]{0, 1, 2, 0, 2, 3};
    const unsigned char areas[]{area, area};
    if (mode == 4) {
        const float bottom = y - field.step;
        const float box[]{
            x, bottom, z, x + width, bottom, z, x + width, bottom, z + width, x, bottom, z + width,
            x, y,      z, x + width, y,      z, x + width, y,      z + width, x, y,      z + width};
        const int faces[]{0, 3, 7, 0, 7, 4, 1, 5, 6, 1, 6, 2, 0, 1, 2, 0, 2, 3,
                          4, 7, 6, 4, 6, 5, 0, 4, 5, 0, 5, 1, 3, 2, 6, 3, 6, 7};
        const unsigned char faceAreas[]{0, 0, 0, 0, 0, 0, area, area, 0, 0, 0, 0};
        return rgnGroundBuildRasterizeTriangles(
            &field.context, box, faces, faceAreas, 12, field.value, 0);
    }
    if (mode == 0)
        return rgnGroundBuildRasterizeTriangle(
            &field.context, vertices, vertices + 3, vertices + 6, area, field.value, 0);
    if (mode == 1)
        return rgnGroundBuildRasterizeTriangles(
            &field.context, vertices, indices, areas, 2, field.value, 0);
    if (mode == 2)
        return rgnGroundBuildRasterizeTriangles(
            &field.context, vertices, shortIndices, areas, 2, field.value, 0);
    const float flat[]{x,
                       y,
                       z,
                       x + width,
                       y,
                       z,
                       x + width,
                       y,
                       z + width,
                       x,
                       y,
                       z,
                       x + width,
                       y,
                       z + width,
                       x,
                       y,
                       z + width};
    return rgnGroundBuildRasterizeTriangles(&field.context, flat, areas, 2, field.value, 0);
}

bool rawContracts() {
    bool ok = true;
    std::size_t cases{};
    for (float step : {.25F, 1.F, 4.F})
        for (float base : {-17.F, 31.F})
            for (float height : {0.F, 8190.F, 8191.F, 8192.F, 10000.F, 1.0e10F})
                for (int mode = 0; mode < 5; ++mode)
                    for (unsigned char area :
                         {static_cast<unsigned char>(RGN_GROUND_BUILD_WALKABLE_AREA),
                          static_cast<unsigned char>(RGN_GROUND_BUILD_NULL_AREA)}) {
                        Field field(step, base * step);
                        if (!require(field.ready, "raw raster field must initialize"))
                            return false;
                        const auto status = raster(field, height, mode, area);
                        const bool valid = mode == 4 ? height <= RGN_GROUND_BUILD_SPAN_MAX_HEIGHT
                                                     : height < RGN_GROUND_BUILD_SPAN_MAX_HEIGHT;
                        ok &= require(
                            status
                                == (valid ? rgnGroundBuildRasterizationStatus::success
                                          : rgnGroundBuildRasterizationStatus::invalidInput),
                            "all raster overloads must share representability refusals");
                        ok &= require(field.spans() == (valid ? (mode == 0 ? 10 : 16) : 0),
                                      "failed first span must not write a saturated raw prefix");
                        if (valid)
                            for (int i = 0; i < 16; ++i)
                                for (const auto* span = field.value.spans[i]; span;
                                     span = span->next)
                                    ok &= require(
                                        span->smin
                                                == (mode == 4
                                                        ? std::max(0, static_cast<int>(height) - 1)
                                                        : static_cast<int>(height))
                                            && span->smax
                                                   == (mode == 4
                                                           ? std::max(1, static_cast<int>(height))
                                                           : static_cast<int>(height) + 1)
                                            && span->area == area,
                                        "raw heights/areas must retain exact encoded values");
                        ++cases;
                    }
    std::cout << "raw raster variants: " << cases << '\n';
    return ok;
}

void* rejectAllocation(std::size_t, rgnGroundBuildAllocHint) {
    return nullptr;
}
bool allocationContracts() {
    bool ok = true;
    for (int mode = 0; mode < 5; ++mode) {
        Field field(1, 0);
        if (!require(field.ready, "allocation fixture field"))
            return false;
        rgnGroundBuildAllocSetCustom(rejectAllocation, nullptr);
        const auto status = raster(field, 1, mode, RGN_GROUND_BUILD_WALKABLE_AREA);
        rgnGroundBuildAllocSetCustom(nullptr, nullptr);
        ok &= require(status == rgnGroundBuildRasterizationStatus::allocationFailure
                          && field.spans() == 0,
                      "owned allocation failure must remain distinct from representation refusal");
    }
    return ok;
}

rgn::GroundBuildSettings settings(float step, rgn::GroundRegionPartitioning partition) {
    rgn::GroundBuildSettings value;
    value.cellSize = value.cellHeight = value.agentHeight = step;
    value.agentRadius = 0;
    value.minimumRegionSize = value.mergedRegionSize = 0;
    value.maximumGeneratedLinks = value.maximumInspectionCells = 0;
    value.maximumEdgeLength = value.detailSampleDistance = 0;
    value.regionPartitioning = partition;
    return value;
}
rgn::TriangleSoup floor(float step, rgn::Vec3 origin, float height) {
    const float z = origin.z + height * step;
    const rgn::Vec3 a{origin.x, origin.y, z}, b{origin.x + 12 * step, origin.y, z},
        c{origin.x + 12 * step, origin.y + 12 * step, z}, d{origin.x, origin.y + 12 * step, z};
    return rgn::TriangleSoup(std::vector<rgn::Triangle>{{a, c, d}, {a, b, c}});
}
bool publicContracts() {
    using namespace rgn;
    bool ok = true;
    std::size_t refusals{};
    std::size_t engineRefusals{};
    for (auto partition : {GroundRegionPartitioning::watershed,
                           GroundRegionPartitioning::monotone,
                           GroundRegionPartitioning::layers})
        for (float step : {.25F, 1.F, 4.F})
            for (float offset : {-17.F, 31.F}) {
                const Vec3 origin{-17 * step, 31 * step, offset * step};
                const auto policy = settings(step, partition);
                const Aabb bounds{
                    origin,
                    {origin.x + 12 * step, origin.y + 12 * step, origin.z + 2.0e10F * step}};
                GroundNavigationProvider provider;
                if (!require(bool(provider.build(floor(step, origin, 1), bounds, policy)),
                             "unused tall bounds must not impose a blanket height cap"))
                    return false;
                const auto revision = provider.revision();
                const auto polygons = provider.field().polygonCount;
                NavigationEngine engine;
                const auto region = engine.buildGround(floor(step, origin, 1), bounds, policy);
                if (!require(bool(region),
                             "Engine control must publish through its existing owner"))
                    return false;
                const auto engineBefore = engine.groundInfo(region.region);
                if (!require(engineBefore.has_value(),
                             "Engine control metadata must remain observable"))
                    return false;
                for (float height : {8191.F, 8192.F, 10000.F, 1.0e10F}) {
                    const auto result = provider.build(floor(step, origin, height), bounds, policy);
                    ok &= require(
                        result.status == GroundBuildStatus::invalidInput
                            && provider.revision() == revision
                            && provider.field().polygonCount == polygons,
                        "unrepresentable candidate must refuse without replacing admitted state");
                    ++refusals;
                    const auto engineResult =
                        engine.buildGround(floor(step, origin, height), bounds, policy);
                    const auto engineAfter = engine.groundInfo(region.region);
                    ok &= require(
                        engineResult.status == NavigationEngineStatus::invalidInput && engineAfter
                            && engineAfter->polygonCount == engineBefore->polygonCount,
                        "Engine must preserve the typed provider refusal and admitted region");
                    ++engineRefusals;
                }
                const Vec3 start{origin.x + 3 * step, origin.y + 3 * step, origin.z + step};
                const Vec3 goal{origin.x + 9 * step, origin.y + 9 * step, origin.z + step};
                ok &= require(
                    bool(provider.findPath(start, goal)) && bool(provider.findPath(goal, start)),
                    "retained admitted routes must survive encoding refusals in both directions");
            }
    std::cout << "public raster encoding refusals: " << refusals << '\n';
    std::cout << "engine raster encoding refusals: " << engineRefusals << '\n';
    return ok;
}
} // namespace

int main() {
    bool ok = encoding();
    ok &= rawContracts();
    ok &= allocationContracts();
    ok &= publicContracts();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
