#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/geometry/geometry_provider.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <array>
#include <cstddef>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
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
    const auto retainedLodBytes = engine.runtimeStats().retainedPayloadBytes;
    bool ok = require(regions.size() == levels.size() && source.visits == 1,
                      "LOD builds must capture the host once and publish every level");
    ok &= require(retainedLodBytes > triangles.size() * sizeof(Triangle),
                  "LOD retention must include baked data in addition to the shared source");
    std::size_t polygonChecksum{};
    for (const auto& region : regions) {
        const auto field = engine.groundInfo(region.region);
        const auto streamState = engine.groundStreamState(region.region);
        ok &= require(streamState && streamState->activeTileCount > 0
                          && streamState->coarseTileCount == 0
                          && streamState->pendingRefinementCount == 0
                          && streamState->refinementStatus == GroundStreamingStatus::success,
                      "Engine must expose live stream state without a geometry resubmission");
        ok &= require(field && field->polygonCount > 0, "each LOD must contain navigation data");
        if (field)
            polygonChecksum += field->polygonCount;
    }
    std::cout << "lods=" << regions.size() << " input_triangles=" << triangles.size()
              << " one_snapshot_payload=" << triangles.size() * sizeof(Triangle)
              << " polygon_checksum=" << polygonChecksum
              << " retained_lod_bytes=" << retainedLodBytes << '\n';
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
    ok &= require(engine.runtimeStats().retainedPayloadBytes == 0,
                  "removing every region must release its retained source reservation");

    const TriangleSoup floor(
        {{{0, 0, 0}, {32, 32, 0}, {0, 32, 0}}, {{0, 0, 0}, {32, 0, 0}, {32, 32, 0}}});
    // A generation owns its charge, including when a separate owner keeps it alive.
    auto probeBudget =
        std::make_shared<RetainedMemoryBudget>(std::numeric_limits<std::size_t>::max());
    std::size_t bakedBytes{};
    {
        GroundNavigationProvider probeProvider(probeBudget);
        ok &= require(static_cast<bool>(probeProvider.build(floor, bounds)),
                      "baked calibration must build");
        bakedBytes = probeBudget->used();
        ok &= require(bakedBytes > 0, "baked mesh and query pools must have a reservation");
    }
    ok &= require(probeBudget->used() == 0, "provider destruction releases its baked charge");
    auto exactBudget = std::make_shared<RetainedMemoryBudget>(bakedBytes);
    auto generation = std::make_shared<GroundNavigationProvider>(exactBudget);
    ok &= require(static_cast<bool>(generation->build(floor, bounds)),
                  "exact baked budget must admit one generation");
    ok &=
        require(generation->build(floor, bounds).status == GroundBuildStatus::budgetExceeded
                    && generation->valid() && exactBudget->used() == bakedBytes,
                "replacement requires coexistence admission and must preserve the old generation");
    auto heldGeneration = generation;
    generation.reset();
    ok &= require(exactBudget->used() == bakedBytes, "a retained old generation must stay charged");
    heldGeneration.reset();
    ok &= require(exactBudget->used() == 0, "last old-generation owner releases the charge");
    NavigationEngineSettings exactBakeSettings;
    exactBakeSettings.maximumRetainedBytes = bakedBytes;
    NavigationEngine exactBake(exactBakeSettings);
    const auto originalBake = exactBake.buildGround(floor, bounds, GroundBuildSettings{});
    ok &= require(static_cast<bool>(originalBake), "exact Engine baked budget must admit a region");
    if (originalBake) {
        const auto replacement =
            exactBake.replaceGround(originalBake.region, floor, bounds, GroundBuildSettings{});
        ok &= require(
            replacement.status == NavigationEngineStatus::budgetExceeded
                && exactBake.groundInfo(originalBake.region).has_value()
                && exactBake.runtimeStats().retainedPayloadBytes == bakedBytes,
            "Engine replacements must retain the old generation and report the budget category");
        static_cast<void>(exactBake.removeRegion(originalBake.region));
    }
    NavigationEngineSettings noBakeSettings;
    noBakeSettings.maximumRetainedBytes = bakedBytes - 1;
    NavigationEngine noBake(noBakeSettings);
    ok &=
        require(!noBake.buildGround(floor, bounds, GroundBuildSettings{})
                    && noBake.regionCount() == 0 && noBake.runtimeStats().retainedPayloadBytes == 0,
                "direct Engine builds must not bypass the shared baked-payload budget");
    const auto calibration =
        engine.buildGroundStream(floor, bounds, levels.front().ground.buildSettings(), limited);
    if (!require(static_cast<bool>(calibration), "retention fixture must build"))
        return EXIT_FAILURE;
    const auto oneCapture = engine.runtimeStats().retainedPayloadBytes;
    std::cout << "standalone_baked_bytes=" << bakedBytes
              << " one_stream_retained_bytes=" << oneCapture << '\n';
    static_cast<void>(engine.removeRegion(calibration.region));
    NavigationEngineSettings boundedSettings;
    boundedSettings.maximumRetainedBytes = oneCapture;
    NavigationEngine bounded(boundedSettings);
    const auto first =
        bounded.buildGroundStream(floor, bounds, levels.front().ground.buildSettings(), limited);
    GroundStreamingUpdate overBudget;
    const auto second = bounded.buildGroundStream(
        floor, bounds, levels.front().ground.buildSettings(), limited, &overBudget);
    ok &= require(first && !second && overBudget.status == GroundStreamingStatus::budgetExceeded
                      && bounded.regionCount() == 1
                      && bounded.runtimeStats().retainedPayloadBytes == oneCapture,
                  "separate regions must compete for one Engine source budget");
    if (first) {
        const auto update = bounded.synchronizeGroundStream(
            first.region, floor, bounds, levels.front().ground.buildSettings(), limited);
        const auto retained = bounded.groundInfo(first.region);
        ok &= require(
            update.status == GroundStreamingStatus::budgetExceeded && retained
                && retained->polygonCount > 0
                && bounded.runtimeStats().retainedPayloadBytes == oneCapture,
            "replacement rejection must retain the old source and release the failed reservation");
        static_cast<void>(bounded.removeRegion(first.region));
    }
    const std::array<NavigationGroundLodLevel, 2> sharedLevels{levels.front(), levels.front()};
    ok &= require(bounded.buildGroundLod(floor, bounds, sharedLevels).empty()
                      && bounded.regionCount() == 0
                      && bounded.runtimeStats().retainedPayloadBytes == 0,
                  "a second baked LOD must not bypass admission, and the batch must roll back");
    boundedSettings.maximumRetainedBytes = 2 * oneCapture;
    NavigationEngine lodBudget(boundedSettings);
    const auto shared = lodBudget.buildGroundLod(floor, bounds, sharedLevels);
    ok &= require(shared.size() == 2 && lodBudget.runtimeStats().retainedPayloadBytes > oneCapture
                      && lodBudget.runtimeStats().retainedPayloadBytes < 2 * oneCapture,
                  "two LODs must charge two baked payloads but only one shared source");
    if (shared.size() == 2) {
        static_cast<void>(lodBudget.removeRegion(shared.front().region));
        ok &= require(lodBudget.runtimeStats().retainedPayloadBytes == oneCapture,
                      "one remaining LOD keeps one baked payload and the shared source charged");
        static_cast<void>(lodBudget.removeRegion(shared.back().region));
    }
    ok &= require(lodBudget.runtimeStats().retainedPayloadBytes == 0,
                  "the last alias must release the source budget");
    boundedSettings.maximumRetainedBytes = 0;
    NavigationEngine disabled(boundedSettings);
    StreamedGeometry disabledSource(floor.triangles());
    GroundStreamingUpdate disabledUpdate;
    const auto disabledRegion = disabled.buildGroundStream(
        disabledSource, bounds, levels.front().ground.buildSettings(), limited, &disabledUpdate);
    ok &= require(!disabledRegion && disabledSource.visits == 0
                      && disabledUpdate.status == GroundStreamingStatus::budgetExceeded
                      && disabled.runtimeStats().retainedPayloadBytes == 0,
                  "zero retention budget must reject before invoking the geometry provider");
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
