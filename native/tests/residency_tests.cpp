#include <beyond_the_stars/engine/streaming/navigation_streaming_system.h>
#include <beyond_the_stars/engine/streaming/surface_navigation_runtime.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/geometry/geometry_provider.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/streaming/navigation_chunk.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <vector>

namespace {
using namespace beyond_the_stars;

bool check(bool value, const char* message) {
    if (!value)
        std::cerr << message << '\n';
    return value;
}

bool admission(const std::array<std::uint64_t, 4>& order, bool refuseNearest) {
    NavigationStreamingSystem volume({1, 64, 0});
    SurfaceNavigationRuntime surface({1, 64, {}});
    std::vector<std::uint64_t> volumeCalls, surfaceCalls;
    for (const auto id : order) {
        const float x = id == 5 ? 0.F : id == 9 ? 20.F : 4.F;
        const Aabb bounds{{x, 0, 0}, {x + 2, 2, 2}};
        const std::size_t bytes = id == 5 ? 65U : 16U;
        const auto loadVolume = [&, id, bounds]() -> std::shared_ptr<NavigationChunk> {
            volumeCalls.push_back(id);
            if (refuseNearest && id == 3)
                return {};
            const auto built = Volume::empty(bounds, {1, 0, 64});
            auto chunk = std::make_shared<NavigationChunk>();
            if (!built || !chunk->addVolume(built.volume))
                return {};
            return chunk;
        };
        const auto loadSurface = [&, id, x]() -> std::shared_ptr<const GeometryProvider> {
            surfaceCalls.push_back(id);
            if (refuseNearest && id == 3)
                return {};
            return std::make_shared<TriangleSoup>(std::vector<Triangle>{
                {{x, 0, 0}, {x + 2, 0, 0}, {x + 2, 2, 0}},
                {{x, 0, 0}, {x + 2, 2, 0}, {x, 2, 0}},
            });
        };
        if (!volume.registerChunk({id, bounds, loadVolume, bytes})
            || !surface.registerTile({id, bounds, loadSurface, {}, bytes}))
            return false;
    }
    const auto vi = volume.addInvoker({0, 1, 1}, 100, 110);
    const auto si = surface.addInvoker({0, 1, 1}, 100, 110);
    // This closer invoker does not request the far tile: its zero radius must not boost priority.
    const auto unrelatedVolume = volume.addInvoker({19, 1, 1}, 0, 0);
    const auto unrelatedSurface = surface.addInvoker({19, 1, 1}, 0, 0);
    if (!vi || !si || !unrelatedVolume || !unrelatedSurface || !volume.update()
        || !surface.update())
        return false;
    const std::uint64_t expected = refuseNearest ? 7 : 3;
    const std::vector<std::uint64_t> expectedCalls =
        refuseNearest ? std::vector<std::uint64_t>{3, 7} : std::vector<std::uint64_t>{3};
    bool ok = check(volume.loadedChunkIds() == std::vector<std::uint64_t>{expected},
                    "Volume must load nearest affordable terrain, using stable IDs for ties");
    ok &= check(surface.tile(expected) && surface.stats().loadedTiles == 1,
                "Surface must share deterministic admission priority");
    ok &= check(volumeCalls == expectedCalls && surfaceCalls == expectedCalls,
                "rejected loads must leave quota for the next candidate, without loading oversized "
                "terrain");
    ok &= check(volume.stats().estimatedLoadedBytes == 16 && surface.stats().loadedBytes == 16,
                "failed loaders must not consume residency bytes");
    // Retain the admitted terrain through hysteresis rather than retrying a nearer failure.
    ok &= check(volume.update() && surface.update() && volumeCalls == expectedCalls
                    && surfaceCalls == expectedCalls,
                "an unchanged fully admitted generation must not reload terrain");
    ok &= check(volume.updateInvoker({*vi, {21, 1, 1}, 1, 2})
                    && surface.updateInvoker({*si, {21, 1, 1}, 1, 2}) && volume.update()
                    && surface.update() && volume.loaded(9) && surface.tile(9),
                "moving interest must release quota and admit the new nearest terrain");
    return ok;
}
} // namespace

int main() {
    std::array<std::uint64_t, 4> order{3, 5, 7, 9};
    bool ok = true;
    do {
        for (const bool refused : {false, true})
            ok &= admission(order, refused);
    } while (std::next_permutation(order.begin(), order.end()));
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
