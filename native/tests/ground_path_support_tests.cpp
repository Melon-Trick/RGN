#include <beyond_the_stars/navigation/navigation.h>

#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

#include "ground_path_support.h"

namespace {
bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

bool sampledSupport(beyond_the_stars::Vec3 offset, bool reverse) {
    using namespace beyond_the_stars;
    const std::vector<Triangle> triangles{
        {offset, offset + Vec3{16, 16, 2}, offset + Vec3{0, 16, 0}},
        {offset, offset + Vec3{16, 0, 2}, offset + Vec3{16, 16, 2}},
    };
    GroundBuildSettings build;
    build.maximumGeneratedLinks = 0;
    GroundNavigationProvider provider;
    if (!provider.build(
            TriangleSoup(triangles), {offset - Vec3{0, 0, 1}, offset + Vec3{16, 16, 4}}, build))
        return require(false, "support fixture must build a sloped native surface");
    const Vec3 a = offset + Vec3{2, 2, 0.25F};
    const Vec3 b = offset + Vec3{14, 14, 1.75F};
    auto result = provider.findPath(reverse ? b : a, reverse ? a : b);
    if (!result || result.path.points.size() < 3)
        return require(false, "support fixture must return native sampled points");
    const Path& path = result.path;
    bool ok = require(ground_test::unsupportedPathPoints(path) == 0,
                      "all native samples must lie on their selected detailed triangles");
    for (const auto index : {std::size_t{0}, path.points.size() / 2, path.points.size() - 1}) {
        for (const Vec3 shift : {Vec3{0, 0, 1}, Vec3{40, 0, 0}}) {
            auto corrupted = path;
            corrupted.points[index].position = corrupted.points[index].position + shift;
            ok &= require(ground_test::unsupportedPathPoints(corrupted) == 1,
                          "reject an unsupported origin, interior sample or arrival");
        }
    }
    auto corrupted = path;
    corrupted.points.back().position.z = std::numeric_limits<float>::quiet_NaN();
    ok &= require(ground_test::unsupportedPathPoints(corrupted) == 1,
                  "nonfinite arrivals must not pass support checks");
    corrupted = path;
    corrupted.topology.front().lastPathPoint = 0;
    ok &= require(ground_test::unsupportedPathPoints(corrupted) == path.points.size() - 1,
                  "unrelated point ranges must not supply a sample's support");
    corrupted.topology.clear();
    ok &= require(ground_test::unsupportedPathPoints(corrupted) == path.points.size(),
                  "missing retained topology must reject every sample");
    ok &= require(!ground_test::supportedPathPoint({}, 0)
                      && !ground_test::supportedPathPoint(path, path.points.size()),
                  "empty paths and out-of-range indices must be rejected safely");
    return ok;
}
} // namespace

int main() {
    bool ok = true;
    for (const beyond_the_stars::Vec3 offset : {beyond_the_stars::Vec3{}, {-200, 300, -20}})
        for (bool reverse : {false, true})
            ok &= sampledSupport(offset, reverse);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
