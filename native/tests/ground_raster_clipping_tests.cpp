#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <ground_builder.h>
#include <ground_builder_rasterization_contract.h>
#include <iostream>
#include <limits>
#include <vector>

namespace {
bool cellCoordinates() {
    using rgnGroundBuildRasterizationDetail::prepareCellIndex;
    bool ok = true;
    // Preserve legacy truncation, including negative fractions, where the old
    // conversion is defined. The matrix below exercises the overflow repairs.
    for (int quarter = -4096; quarter <= 4096; ++quarter) {
        const float position = static_cast<float>(quarter) * .25F;
        ok &= prepareCellIndex(position, 0, 1, 1, -1024, 1024) == static_cast<int>(position);
    }
    const float largest = std::numeric_limits<float>::max();
    const float smallest = std::numeric_limits<float>::denorm_min();
    const float infinity = std::numeric_limits<float>::infinity();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const int maximum = std::numeric_limits<int>::max();
    const int minimum = std::numeric_limits<int>::min();
    // Subtraction overflow must retain a useful interior index after rescaling;
    // clamping infinity alone would wrongly turn 2 into the last cell (15).
    ok &= prepareCellIndex(largest, -largest, largest, 1 / largest, 0, 15) == 2;
    ok &= prepareCellIndex(-largest, largest, largest, 1 / largest, -15, 0) == -2;
    ok &= prepareCellIndex(largest, 0, smallest, infinity, 0, 15) == 15;
    ok &= prepareCellIndex(-largest, 0, smallest, infinity, -1, 15) == -1;
    ok &= prepareCellIndex(0, 0, smallest, infinity, -1, 15) == 0;
    ok &= prepareCellIndex(static_cast<float>(maximum), 0, 1, 1, minimum, maximum) == maximum;
    const float below = std::nextafter(static_cast<float>(maximum), 0.F);
    ok &= prepareCellIndex(below, 0, 1, 1, minimum, maximum) == static_cast<int>(below);
    ok &= prepareCellIndex(static_cast<float>(minimum), 0, 1, 1, minimum, maximum) == minimum;
    ok &= !prepareCellIndex(nan, 0, 1, 1, 0, 15) && !prepareCellIndex(0, infinity, 1, 1, 0, 15)
          && !prepareCellIndex(0, 0, infinity, 1, 0, 15) && !prepareCellIndex(0, 0, 0, 1, 0, 15)
          && !prepareCellIndex(0, 0, 1, nan, 0, 15) && !prepareCellIndex(0, 0, 1, -1, 0, 15)
          && !prepareCellIndex(0, 0, 1, 1, 15, 0);
    return ok;
}

int raw(float extent, int axes, int mode, float scale, float offset) {
    rgnGroundBuildContext context(false);
    rgnGroundBuildHeightfield field;
    const float origin = offset * scale;
    const float minimum[]{origin, origin, origin},
        maximum[]{origin + 4 * scale, origin + 16 * scale, origin + 4 * scale};
    if (!rgnGroundBuildCreateHeightfield(&context, field, 4, 4, minimum, maximum, scale, scale))
        std::abort();
    const float x = (axes & 1 ? extent : 16) * scale, z = (axes & 2 ? extent : 16) * scale;
    const float y = origin + scale;
    const float vertices[]{origin - x,
                           y,
                           origin - z,
                           origin + x,
                           y,
                           origin - z,
                           origin + x,
                           y,
                           origin + z,
                           origin - x,
                           y,
                           origin + z,
                           origin,
                           y,
                           origin};
    const int quad[]{0, 1, 2, 0, 2, 3}, fan[]{0, 1, 4, 1, 2, 4, 2, 3, 4, 3, 0, 4};
    const unsigned short shortQuad[]{0, 1, 2, 0, 2, 3};
    const unsigned char areas[]{RGN_GROUND_BUILD_WALKABLE_AREA,
                                RGN_GROUND_BUILD_WALKABLE_AREA,
                                RGN_GROUND_BUILD_WALKABLE_AREA,
                                RGN_GROUND_BUILD_WALKABLE_AREA};
    rgnGroundBuildRasterizationStatus status{};
    if (mode == 0)
        status = rgnGroundBuildRasterizeTriangles(&context, vertices, quad, areas, 2, field, 0);
    else if (mode == 1)
        status =
            rgnGroundBuildRasterizeTriangles(&context, vertices, shortQuad, areas, 2, field, 0);
    else if (mode == 2)
        status = rgnGroundBuildRasterizeTriangles(&context, vertices, fan, areas, 4, field, 0);
    else {
        std::array<float, 18> flat{};
        for (int i = 0; i < 6; ++i)
            std::copy_n(vertices + static_cast<std::ptrdiff_t>(quad[i]) * 3,
                        3,
                        flat.data() + static_cast<std::ptrdiff_t>(i) * 3);
        status = rgnGroundBuildRasterizeTriangles(&context, flat.data(), areas, 2, field, 0);
    }
    int cells{};
    for (int i = 0; i < 16; ++i)
        cells += field.spans[i] != nullptr;
    const bool ok = status == rgnGroundBuildRasterizationStatus::success && cells == 16;
    if (!ok)
        std::cout << "raw," << extent << ',' << axes << ',' << mode << ',' << scale << ',' << offset
                  << ',' << static_cast<int>(status) << ',' << cells << '\n';
    return ok ? 0 : 1;
}

bool normalClassification(const float* vertices, float angle, bool reverse, bool walkable) {
    rgnGroundBuildContext context(false);
    const int indices[]{0, 2, 1, 0, 3, 2};
    const int opposite[]{0, 1, 2, 0, 2, 3};
    unsigned char marked[]{0, 0};
    unsigned char cleared[]{RGN_GROUND_BUILD_WALKABLE_AREA, 3};
    const int* selected = reverse ? opposite : indices;
    rgnGroundBuildMarkWalkableTriangles(&context, angle, vertices, 4, selected, 2, marked);
    rgnGroundBuildClearUnwalkableTriangles(&context, angle, vertices, 4, selected, 2, cleared);
    const bool admitted = walkable && !reverse;
    return marked[0] == (admitted ? RGN_GROUND_BUILD_WALKABLE_AREA : 0) && marked[1] == marked[0]
           && cleared[0] == (admitted ? RGN_GROUND_BUILD_WALKABLE_AREA : 0)
           && cleared[1] == (admitted ? 3 : 0);
}

int normals(float extent, int axes) {
    const float x = axes & 1 ? extent : 16, z = axes & 2 ? extent : 16;
    const float vertices[]{-x, 1, -z, x, 1, -z, x, 1, z, -x, 1, z};
    rgn::GroundBuildSettings policy;
    bool ok = true;
    for (bool reverse : {false, true})
        ok &= normalClassification(vertices, policy.maximumWalkableSlopeDegrees, reverse, true);
    if (!ok)
        std::cout << "normal," << extent << ',' << axes << '\n';
    return ok ? 0 : 1;
}

int slopedNormal(float extent, int axis, float rise, bool reverse) {
    const float low = -rise * extent, high = rise * extent;
    const float vertices[]{-extent,
                           low,
                           -extent,
                           extent,
                           axis == 0 ? high : low,
                           -extent,
                           extent,
                           high,
                           extent,
                           -extent,
                           axis == 0 ? low : high,
                           extent};
    // Fixture angle45:rise/run .25 is below it,4 is above it. Both margins are
    // deliberate, so this checks range/classification rather than a rounded tie.
    const bool ok = normalClassification(vertices, 45, reverse, rise < 1);
    if (!ok)
        std::cout << "slope," << extent << ',' << axis << ',' << rise << ',' << reverse << '\n';
    return ok ? 0 : 1;
}

int published(float extent,
              int axes,
              bool fan,
              float scale,
              float offset,
              rgn::GroundRegionPartitioning partition) {
    using namespace rgn;
    GroundBuildSettings policy;
    policy.cellSize = policy.cellHeight = policy.agentHeight = scale;
    policy.agentRadius = 0;
    policy.minimumRegionSize = policy.mergedRegionSize = 0;
    policy.maximumGeneratedLinks = policy.maximumInspectionCells = 0;
    policy.maximumEdgeLength = policy.detailSampleDistance = 0;
    policy.regionPartitioning = partition;
    const Vec3 origin{offset * scale, offset * scale, offset * scale};
    const float x = (axes & 1 ? extent : 16) * scale, y = (axes & 2 ? extent : 16) * scale;
    const Vec3 a{origin.x - x, origin.y - y, origin.z + scale},
        b{origin.x + x, origin.y - y, origin.z + scale},
        c{origin.x + x, origin.y + y, origin.z + scale},
        d{origin.x - x, origin.y + y, origin.z + scale},
        center{origin.x, origin.y, origin.z + scale};
    const TriangleSoup geometry(
        fan ? std::vector<Triangle>{{a, b, center}, {b, c, center}, {c, d, center}, {d, a, center}}
            : std::vector<Triangle>{{a, b, c}, {a, c, d}});
    GroundNavigationProvider provider;
    const auto result = provider.build(
        geometry,
        {origin, {origin.x + 12 * scale, origin.y + 12 * scale, origin.z + 16 * scale}},
        policy);
    const bool forward =
        bool(provider.findPath({origin.x + 3 * scale, origin.y + 3 * scale, origin.z + scale},
                               {origin.x + 9 * scale, origin.y + 9 * scale, origin.z + scale}));
    const bool reverse =
        bool(provider.findPath({origin.x + 9 * scale, origin.y + 9 * scale, origin.z + scale},
                               {origin.x + 3 * scale, origin.y + 3 * scale, origin.z + scale}));
    const bool ok = result && forward && reverse;
    if (!ok)
        std::cout << "public," << extent << ',' << axes << ',' << fan << ',' << scale << ','
                  << offset << ',' << static_cast<int>(partition) << ','
                  << static_cast<int>(result.status) << ',' << result.field.polygonCount << ','
                  << forward << ',' << reverse << '\n';
    return ok ? 0 : 1;
}

} // namespace

int main() {
    int rawFailures{}, normalFailures{}, publicFailures{}, rawCases{}, normalCases{}, publicCases{};
    for (float extent : {16.F, 1e3F, 1e6F, 1e8F, 1e10F, 1e20F})
        for (int axes : {1, 2, 3}) {
            normalFailures += normals(extent, axes);
            ++normalCases;
            for (float scale : {.25F, 1.F, 4.F})
                for (float offset : {-17.F, 31.F}) {
                    for (int mode = 0; mode < 4; ++mode) {
                        rawFailures += raw(extent, axes, mode, scale, offset);
                        ++rawCases;
                    }
                    for (auto partition : {rgn::GroundRegionPartitioning::watershed,
                                           rgn::GroundRegionPartitioning::monotone,
                                           rgn::GroundRegionPartitioning::layers})
                        for (bool fan : {false, true}) {
                            publicFailures +=
                                published(extent, axes, fan, scale, offset, partition);
                            ++publicCases;
                        }
                }
        }
    for (int axes : {1, 2, 3}) {
        normalFailures += normals(1e-30F, axes);
        ++normalCases;
    }
    int slopeFailures{}, slopeCases{};
    for (float extent : {1e-30F, 1.F, 1e10F, 1e20F})
        for (int axis : {0, 2})
            for (float rise : {.25F, 4.F})
                for (bool reverse : {false, true}) {
                    slopeFailures += slopedNormal(extent, axis, rise, reverse);
                    ++slopeCases;
                }
    std::cout << "SUMMARY raw=" << rawFailures << '/' << rawCases << " normal=" << normalFailures
              << '/' << normalCases << " public=" << publicFailures << '/' << publicCases << '\n';
    const bool coordinates = cellCoordinates();
    std::cout << "Cell coordinate boundaries=" << coordinates << '\n';
    std::cout << "SUMMARY slopes=" << slopeFailures << '/' << slopeCases << '\n';
    return rawFailures || normalFailures || publicFailures || slopeFailures || !coordinates
               ? EXIT_FAILURE
               : EXIT_SUCCESS;
}
