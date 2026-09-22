#include <beyond_the_stars/engine/streaming/navigation_residency.h>
#include <beyond_the_stars/engine/streaming/navigation_streaming_system.h>
#include <beyond_the_stars/engine/streaming/surface_navigation_runtime.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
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
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../tools/scene/obj_mesh.h"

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

struct SharedWorld {
    NavigationStreamingSystem volume;
    SurfaceNavigationRuntime surface;
    bool refuse{};
    NavigationInvokerId vi{}, si{};

    explicit SharedWorld(std::size_t count, std::size_t bytes = 64)
        : volume({count, bytes, 0}), surface({count, bytes, {}}) {
        for (std::uint64_t id = 1; id <= 3; ++id) {
            const float x = static_cast<float>(id - 1) * 10;
            const Aabb bounds{{x, 0, 0}, {x + 2, 2, 2}};
            const auto loadVolume = [this, bounds]() -> std::shared_ptr<NavigationChunk> {
                if (refuse)
                    throw std::runtime_error("refused replacement");
                const auto built = Volume::empty(bounds, {1, 0, 64});
                auto chunk = std::make_shared<NavigationChunk>();
                if (!built || !chunk->addVolume(built.volume))
                    return {};
                return chunk;
            };
            const auto loadSurface = [this, x]() -> std::shared_ptr<const GeometryProvider> {
                if (refuse)
                    throw std::runtime_error("refused replacement");
                return std::make_shared<TriangleSoup>(
                    std::vector<Triangle>{{{x, 0, 0}, {x + 2, 0, 0}, {x + 2, 2, 0}},
                                          {{x, 0, 0}, {x + 2, 2, 0}, {x, 2, 0}}});
            };
            if (!volume.registerChunk({id, bounds, loadVolume, 16})
                || !surface.registerTile({id, bounds, loadSurface, {}, 16}))
                throw std::runtime_error("registration failed");
        }
        vi = volume.addInvoker({1, 1, 1}, 100, 110).value();
        si = surface.addInvoker({1, 1, 1}, 100, 110).value();
    }
    bool policy(NavigationResidencySettings settings) {
        return volume.configureResidency(settings) && surface.configureResidency(settings);
    }
    bool hint(std::uint64_t id, NavigationResidencyHint value) {
        return volume.setResidencyHint(id, value) && surface.setResidencyHint(id, value);
    }
    bool move(float x, float radius = 100) {
        return volume.updateInvoker({vi, {x, 1, 1}, radius, radius + 1})
               && surface.updateInvoker({si, {x, 1, 1}, radius, radius + 1});
    }
    bool velocity(float x) {
        return volume.setInvokerVelocity(vi, {x, 0, 0})
               && surface.setInvokerVelocity(si, {x, 0, 0});
    }
    bool update() {
        return volume.update() && surface.update();
    }
    bool resident(std::uint64_t id) const {
        return volume.loaded(id) && surface.tile(id);
    }
    bool absent(std::uint64_t id) const {
        return !volume.loaded(id) && !surface.tile(id);
    }
};

bool adaptive() {
    SharedWorld world(1);
    bool ok = check(world.update() && world.resident(1) && world.move(21) && world.update()
                        && world.resident(1),
                    "default hysteresis must stay compatible");
    world.refuse = true;
    ok &= check(world.policy(NavigationResidencySettings{}.eviction()) && world.update()
                    && world.resident(1),
                "failed replacement must preserve the resident world");
    ok &= check(world.volume.stats().failedLoadCount == 2
                    && world.surface.stats().failedBuildCount == 2,
                "both failed replacement attempts must be accounted");
    world.refuse = false;
    ok &= check(world.update() && world.resident(3) && world.absent(1),
                "closer terrain must replace a lower priority resident under pressure");
    ok &= check(world.hint(3, NavigationResidencyHint{}.pin()) && world.move(1) && world.update()
                    && world.resident(3),
                "pinned corridors must survive distance pressure");
    ok &= check(world.hint(3, NavigationResidencyHint{}.rebuildCost(100))
                    && world.policy(NavigationResidencySettings{}.eviction().rebuildWeight(1))
                    && world.update() && world.resident(3),
                "expensive resident rebuild must bias retention");
    ok &= check(world.hint(3, {}) && world.update() && world.resident(1),
                "releasing a rebuild hint must restore normal eviction priority");
    ok &=
        check(world.move(11) && world.policy(NavigationResidencySettings{}.eviction().retention(20))
                  && world.update() && world.resident(1),
              "retention distance must prevent small oscillations");
    ok &= check(world.policy(NavigationResidencySettings{}.eviction()) && world.update()
                    && world.resident(2),
                "removing retention bias must permit a better replacement");
    ok &= check(
        !world.volume.setResidencyHint(99, {}) && !world.surface.setResidencyHint(99, {})
            && !world.volume.setInvokerVelocity(99, {}) && !world.surface.setInvokerVelocity(99, {})
            && !world.volume.configureResidency(NavigationResidencySettings{}.prediction(-1))
            && !world.surface.configureResidency(NavigationResidencySettings{}.prediction(-1)),
        "invalid settings and absent identities must fail without mutation");
    return ok;
}

bool anticipation() {
    SharedWorld world(3, 32);
    bool ok = check(world.move(1, 0)
                        && world.policy(NavigationResidencySettings{}.prediction(2).eviction())
                        && world.velocity(10) && world.update() && world.resident(1)
                        && world.resident(2) && world.absent(3),
                    "anticipation must load intermediate terrain within byte quota");
    ok &= check(world.hint(1, NavigationResidencyHint{}.pin())
                    && world.hint(2, NavigationResidencyHint{}.pin()) && world.move(21, 0)
                    && world.update() && world.absent(3),
                "pins must not bypass budgets even when current demand cannot load");
    ok &= check(world.hint(1, {}) && world.update() && world.absent(1) && world.resident(3)
                    && world.resident(2),
                "releasing a pin must restore capacity");
    ok &= check(world.hint(2, {}) && world.velocity(-10) && world.update() && world.resident(2)
                    && world.resident(3),
                "reverse prediction must preserve intermediate terrain");
    ok &= check(world.velocity(0) && world.update() && world.absent(2) && world.resident(3),
                "stopped motion must release speculative terrain");
    ok &= check(world.volume.stats().estimatedLoadedBytes == 16
                    && world.surface.stats().loadedBytes == 16,
                "resident estimates must reflect completed evictions");
    return ok;
}

bool corpus(const char* filename) {
    const auto mesh = bts_scene::readObj(filename);
    const float width = mesh.bounds.size().x + 10;
    SurfaceNavigationRuntime runtime({1, 64, {}});
    bool edited{};
    auto geometry = [&](float offset) {
        auto triangles = mesh.triangles;
        const Vec3 shift{offset, 0, edited ? 0.25F : 0.F};
        for (auto& triangle : triangles) {
            triangle.a += shift;
            triangle.b += shift;
            triangle.c += shift;
        }
        return std::make_shared<TriangleSoup>(std::move(triangles));
    };
    for (std::uint64_t id = 1; id <= 2; ++id) {
        const float offset = id == 1 ? 0 : width;
        auto bounds = mesh.bounds;
        bounds.min.x += offset;
        bounds.max.x += offset;
        if (!runtime.registerTile({id, bounds, [&, offset] { return geometry(offset); }, {}, 64}))
            return false;
    }
    const auto invoker = runtime.addInvoker(mesh.bounds.center(), width * 3, width * 4);
    if (!invoker || !runtime.configureResidency(NavigationResidencySettings{}.eviction())
        || !runtime.update())
        return false;
    const auto retained = runtime.tile(1);
    if (!retained)
        return false;
    for (unsigned phase = 0; phase < 4; ++phase) {
        const std::uint64_t id = phase % 2 == 0 ? 2 : 1;
        const float offset = id == 1 ? 0 : width;
        edited = phase >= 2;
        if (!runtime.updateInvoker(
                {*invoker, mesh.bounds.center() + Vec3{offset, 0, 0}, width * 3, width * 4})
            || !runtime.update() || !runtime.tile(id) || runtime.tile(3 - id))
            return false;
        SurfaceNavigationProvider oracle;
        if (!oracle.build(*geometry(offset)))
            return false;
        const Vec3 shift{offset, 0, edited ? 0.25F : 0.F};
        std::size_t successes{};
        for (std::size_t i = 0; i < mesh.triangles.size();
             i += std::max<std::size_t>(1, mesh.triangles.size() / 16)) {
            const auto& t = mesh.triangles[i];
            const Vec3 start = (t.a * 2 + t.b + t.c) / 4 + shift;
            const Vec3 end = (t.a + t.b * 2 + t.c) / 4 + shift;
            for (const bool reverse : {false, true}) {
                const auto expected = oracle.findPath(reverse ? end : start, reverse ? start : end);
                const auto actual = runtime.findPath(reverse ? end : start, reverse ? start : end);
                if (!check(actual.status == expected.status
                               && actual.path.length == expected.path.length
                               && actual.path.points.size() == expected.path.points.size(),
                           "external terrain changed route after pressure eviction/reload"))
                    return false;
                successes += actual.status == PathStatus::success ? 1U : 0U;
            }
        }
        if (successes == 0)
            return false;
    }
    return check(retained->valid() && runtime.stats().loadedBytes == 64,
                 "external retained provider and byte quota must survive edited reloads");
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 2)
        return corpus(argv[1]) ? EXIT_SUCCESS : EXIT_FAILURE;
    std::array<std::uint64_t, 4> order{3, 5, 7, 9};
    bool ok = true;
    do {
        for (const bool refused : {false, true})
            ok &= admission(order, refused);
    } while (std::next_permutation(order.begin(), order.end()));
    ok &= adaptive();
    ok &= anticipation();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
