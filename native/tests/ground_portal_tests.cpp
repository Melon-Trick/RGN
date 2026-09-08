#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/topology/ground_portal_generator.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <vector>

namespace {
using namespace beyond_the_stars;
using ground::portal_detail::generatePortals;
using ground::portal_detail::PortalTile;

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

bool seam(bool rotated, bool negative, bool stacked, bool gap) {
    const float offset = negative ? -32.0F : 0.0F;
    const auto point = [&](float along, float across, float height) {
        return Vec3{
            offset + (rotated ? across : along), offset + (rotated ? along : across), height};
    };
    std::vector<Triangle> triangles;
    const auto rectangle = [&](float begin, float end, float across, float height) {
        const Vec3 a = point(begin, across, height);
        const Vec3 b = point(end, across, height);
        const Vec3 c = point(end, across + 3.0F, height);
        const Vec3 d = point(begin, across + 3.0F, height);
        // Rotating by exchanging axes reverses triangle winding.
        triangles.push_back(rotated ? Triangle{a, c, b} : Triangle{a, b, c});
        triangles.push_back(rotated ? Triangle{a, d, c} : Triangle{a, c, d});
    };
    for (int passage = 0; passage < 3; ++passage) {
        const float across = stacked ? 2.0F : 1.0F + static_cast<float>(passage) * 5.0F;
        const float height = stacked ? static_cast<float>(passage) * 4.0F : 0.0F;
        if (gap) {
            rectangle(0.0F, 15.0F, across, height);
            rectangle(17.0F, 32.0F, across, height);
        } else {
            rectangle(0.0F, 32.0F, across, height);
        }
    }
    GroundBuildSettings settings;
    settings.cellSize = 0.25F;
    settings.cellHeight = 0.2F;
    settings.agentRadius = 0.25F;
    settings.minimumRegionSize = 1;
    settings.mergedRegionSize = 4;
    settings.maximumGeneratedLinks = 0;
    const TriangleSoup geometry(triangles);
    auto first = std::make_shared<GroundNavigationProvider>();
    auto second = std::make_shared<GroundNavigationProvider>();
    const Aabb firstBounds{point(-1.0F, -1.0F, -1.0F), point(17.0F, 17.0F, 12.0F)};
    const Aabb secondBounds{point(15.0F, -1.0F, -1.0F), point(33.0F, 17.0F, 12.0F)};
    if (!require(first->build(geometry, firstBounds, settings)
                     && second->build(geometry, secondBounds, settings),
                 "portal fixture tile build failed"))
        return false;
    const int coordinate = negative ? -2 : 0;
    std::array<PortalTile, 2> tiles{
        {{{coordinate, coordinate},
          {point(0.0F, 0.0F, -1.0F), point(16.0F, 16.0F, 12.0F)},
          11,
          first},
         {{coordinate + (rotated ? 0 : 1), coordinate + (rotated ? 1 : 0)},
          {point(16.0F, 0.0F, -1.0F), point(32.0F, 16.0F, 12.0F)},
          22,
          second}}};
    const auto portals = generatePortals(tiles, settings);
    bool ok = require(gap ? portals.empty() : portals.size() >= 3,
                      "generation must preserve every passage/floor but never bridge a gap");
    std::array<bool, 3> reached{};
    for (const auto& connection : portals) {
        ok &= require(connection.fromProvider == 11 && connection.toProvider == 22
                          && connection.portal && connection.portal->valid()
                          && std::abs(connection.entry.z - connection.exit.z)
                                 <= settings.maximumClimb,
                      "portal output must retain provider identity and compatible geometry");
        const float value = stacked ? connection.entry.z
                                    : (rotated ? connection.entry.x : connection.entry.y) - offset;
        for (int passage = 0; passage < 3; ++passage) {
            const float expected = stacked ? static_cast<float>(passage) * 4.0F
                                           : 2.5F + static_cast<float>(passage) * 5.0F;
            if (std::abs(value - expected) < 1.5F)
                reached[static_cast<std::size_t>(passage)] = true;
        }
    }
    ok &= require(gap || std::ranges::all_of(reached, [](bool found) { return found; }),
                  "no independent passage or stacked floor may disappear");
    std::ranges::reverse(tiles);
    ok &= require(generatePortals(tiles, settings) == portals,
                  "input iteration order must not change portal geometry or order");
    tiles[0].providerId = 0;
    ok &= require(generatePortals(tiles, settings).empty(), "anonymous tiles cannot be connected");
    tiles[0].providerId = 22;
    tiles[0].provider.reset();
    ok &=
        require(generatePortals(tiles, settings).empty(), "missing providers cannot be connected");
    tiles[0].provider = second;
    tiles[0].coordinate = {coordinate + 1, coordinate + 1};
    ok &= require(generatePortals(tiles, settings).empty(), "diagonal tiles have no shared seam");
    settings.cellSize = 0.0F;
    ok &= require(generatePortals(tiles, settings).empty(),
                  "invalid policies must produce no portals");
    return ok;
}
} // namespace

int main() {
    bool ok = true;
    for (bool rotated : {false, true})
        for (bool negative : {false, true})
            for (bool stacked : {false, true})
                for (bool gap : {false, true})
                    ok &= seam(rotated, negative, stacked, gap);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
