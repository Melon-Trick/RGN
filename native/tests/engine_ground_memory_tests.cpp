#include <beyond_the_stars/navigation/engine/navigation_engine.h>
#include <beyond_the_stars/navigation/engine/navigation_engine_settings.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_stream.h>
#include <beyond_the_stars/world/geometry/geometry_provider.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <array>
#include <cstddef>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <limits>
#include <vector>

namespace {
using namespace beyond_the_stars;

class StreamedGeometry final : public GeometryProvider {
public:
    explicit StreamedGeometry(const std::vector<Triangle>& triangles) : triangles_(triangles) {}
    void forEachTriangle(const std::function<void(const Triangle&)>& visitor) const override {
        ++visits;
        for (const auto& triangle : triangles_)
            visitor(triangle);
    }
    mutable std::size_t visits{};

private:
    const std::vector<Triangle>& triangles_;
};

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}
} // namespace

int main() {
    using namespace beyond_the_stars;
    std::vector<Triangle> triangles;
    for (int x = 0; x < 32; ++x) {
        for (int y = 0; y < 32; ++y) {
            const float a = static_cast<float>(x);
            const float b = static_cast<float>(y);
            triangles.push_back({{a, b, 0}, {a + 1, b + 1, 0}, {a, b + 1, 0}});
            triangles.push_back({{a, b, 0}, {a + 1, b, 0}, {a + 1, b + 1, 0}});
        }
    }
    StreamedGeometry source(triangles);
    NavigationEngine engine;
    constexpr Aabb bounds{{0, 0, -1}, {32, 32, 3}};
    std::array<NavigationGroundLodLevel, 8> levels;
    for (std::size_t index = 0; index < levels.size(); ++index) {
        levels[index].ground.cellSize = 0.2F + static_cast<float>(index) * 0.05F;
        levels[index].streaming.tileSize = 32;
        levels[index].streaming.coarseCellScale = 1;
        levels[index].streaming.asynchronousRefinement = false;
        levels[index].streaming.maximumInputTriangles = triangles.size();
    }
    const auto regions = engine.buildGroundLod(source, bounds, levels);
    bool ok = require(regions.size() == levels.size() && source.visits == 1,
                      "LOD builds must capture the host once and publish every level");
    std::size_t polygonChecksum{};
    for (const auto& region : regions) {
        const auto field = engine.groundInfo(region.region);
        ok &= require(field && field->polygonCount > 0, "each LOD must contain navigation data");
        if (field)
            polygonChecksum += field->polygonCount;
    }
    std::cout << "lods=" << regions.size() << " input_triangles=" << triangles.size()
              << " one_snapshot_payload=" << triangles.size() * sizeof(Triangle)
              << " polygon_checksum=" << polygonChecksum << '\n';
    // The caller may immediately release its source. Subsequent captures must never alias it.
    triangles.clear();
    if (!regions.empty()) {
        auto settings = levels.front().streaming;
        settings.maximumInputTriangles = 1;
        const TriangleSoup tooMany(
            {{{0, 0, 0}, {32, 32, 0}, {0, 32, 0}}, {{0, 0, 0}, {32, 0, 0}, {32, 32, 0}}});
        const auto rejected = engine.synchronizeGroundStream(regions.front().region,
                                                             tooMany,
                                                             bounds,
                                                             levels.front().ground.buildSettings(),
                                                             settings);
        const auto retained = engine.groundInfo(regions.front().region);
        ok &= require(rejected.status == GroundStreamingStatus::budgetExceeded && retained
                          && rejected.inputTriangleCount == 2 && retained->polygonCount > 0,
                      "capture-budget failure must retain the previous live region");
        for (const auto& region : regions)
            ok &= require(engine.removeRegion(region.region),
                          "every LOD must remain independently removable");
    }
    // Ground counts finite input triangles, including those outside the requested bounds. Keep
    // this existing policy identical for streaming callbacks and contiguous capture.
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const TriangleSoup mixed({{{0, 0, 0}, {32, 32, 0}, {0, 32, 0}},
                              {{nan, 0, 0}, {0, 0, 0}, {0, 0, 0}},
                              {{0, 0, 0}, {32, 0, 0}, {32, 32, 0}}});
    StreamedGeometry mixedStream(mixed.triangles());
    auto limited = levels.front().streaming;
    limited.maximumInputTriangles = 2;
    for (const GeometryProvider* geometry :
         std::array<const GeometryProvider*, 2>{&mixed, &mixedStream}) {
        GroundStreamingUpdate update;
        const auto region = engine.buildGroundStream(
            *geometry, bounds, levels.front().ground.buildSettings(), limited, &update);
        ok &= require(region && update.inputTriangleCount == 2,
                      "non-finite input must not consume the existing finite-triangle budget");
        if (region)
            ok &= require(engine.removeRegion(region.region), "captured source must be releasable");
    }
    levels.back().streaming.maximumInputTriangles = 1;
    ok &= require(engine.buildGroundLod(mixed, bounds, levels).empty() && engine.regionCount() == 0,
                  "a budget-incompatible LOD batch must not leave partially registered levels");
    StreamedGeometry probe(triangles);
    auto invalid = levels.front().streaming;
    invalid.tileSize = 0;
    GroundStreamingUpdate rejected;
    ok &=
        require(!engine.buildGroundStream(
                    probe, bounds, levels.front().ground.buildSettings(), invalid, &rejected)
                    && probe.visits == 0 && rejected.status == GroundStreamingStatus::invalidInput,
                "invalid build settings must not capture geometry before validation");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
