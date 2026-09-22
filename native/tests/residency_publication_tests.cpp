#include <beyond_the_stars/engine/streaming/navigation_residency.h>
#include <beyond_the_stars/engine/streaming/navigation_streaming_system.h>
#include <beyond_the_stars/engine/streaming/surface_navigation_runtime.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/streaming/navigation_chunk.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <new>
#include <stdexcept>
#include <vector>

#include "allocation_failure.h"

namespace {
using namespace beyond_the_stars;
void require(bool value) {
    if (!value)
        throw std::runtime_error("residency publication incoherent");
}

struct VolumeCase {
    NavigationStreamingSystem stream{{1, 64, 0}};
    VolumeId first{}, second{};
    VolumeCase() {
        for (std::uint64_t id = 1; id <= 2; ++id) {
            const float x = id == 1 ? 0.F : 10.F;
            const Aabb bounds{{x, 0, 0}, {x + 2, 2, 2}};
            auto volume = Volume::empty(bounds, {1, 0, 64}).volume;
            require(static_cast<bool>(volume));
            (id == 1 ? first : second) = volume->id();
            auto chunk = std::make_shared<NavigationChunk>();
            require(chunk->addVolume(volume));
            require(stream.registerChunk({id, bounds, [chunk] { return chunk; }, 64}));
        }
        const auto invoker = stream.addInvoker({1, 1, 1}, 100, 110);
        require(invoker && stream.update() && stream.loaded(1));
        require(stream.configureResidency(NavigationResidencySettings{}.eviction()));
        require(stream.updateInvoker({*invoker, {11, 1, 1}, 100, 110}));
    }
    bool update() {
        return stream.update();
    }
    bool coherent() const {
        const bool old = stream.loaded(1), current = stream.loaded(2);
        return old != current && stream.stats().loadedChunks == 1
               && stream.stats().estimatedLoadedBytes == 64
               && stream.registry().volumeIds().size() == 1
               && static_cast<bool>(stream.registry().volume(first)) == old
               && static_cast<bool>(stream.registry().volume(second)) == current;
    }
    bool replaced() const {
        return stream.loaded(2);
    }
};

struct SurfaceCase {
    SurfaceNavigationRuntime stream{{1, 64, {}}};
    SurfaceCase() {
        for (std::uint64_t id = 1; id <= 2; ++id) {
            const float x = id == 1 ? 0.F : 10.F;
            auto mesh = std::make_shared<TriangleSoup>(std::vector<Triangle>{
                {{x, 0, 0}, {x + 2, 0, 0}, {x + 2, 2, 0}}, {{x, 0, 0}, {x + 2, 2, 0}, {x, 2, 0}}});
            require(stream.registerTile(
                {id, {{x, 0, 0}, {x + 2, 2, 2}}, [mesh] { return mesh; }, {}, 64}));
        }
        const auto invoker = stream.addInvoker({1, 1, 1}, 100, 110);
        require(invoker && stream.update() && stream.tile(1));
        require(stream.configureResidency(NavigationResidencySettings{}.eviction()));
        require(stream.updateInvoker({*invoker, {11, 1, 1}, 100, 110}));
    }
    bool update() {
        return stream.update();
    }
    bool coherent() const {
        const bool old = static_cast<bool>(stream.tile(1)),
                   current = static_cast<bool>(stream.tile(2));
        const auto left = stream.findPath({0.5F, 0.5F, 0}, {1.5F, 1.5F, 0});
        const auto right = stream.findPath({10.5F, 0.5F, 0}, {11.5F, 1.5F, 0});
        return old != current && stream.stats().loadedTiles == 1 && stream.stats().loadedBytes == 64
               && (left.status == PathStatus::success) == old
               && (right.status == PathStatus::success) == current;
    }
    bool replaced() const {
        return static_cast<bool>(stream.tile(2));
    }
};

template <class World>
bool campaign(const char* name) {
    for (std::size_t ordinal = 0; ordinal < 4096; ++ordinal) {
        World world;
        allocation_failure::arm(ordinal);
        bool allocationThrew{};
        try {
            static_cast<void>(world.update());
        } catch (const std::bad_alloc&) {
            allocationThrew = true;
        }
        const bool injected = allocation_failure::disarm();
        require(!allocationThrew || injected);
        if (!world.coherent()) {
            std::cerr << name << " incoherent after allocation " << ordinal << '\n';
            return false;
        }
        require(world.update() && world.coherent() && world.replaced());
        if (!injected) {
            std::cout << name << " allocation refusals checked: " << ordinal << '\n';
            return ordinal > 0;
        }
    }
    return false;
}
} // namespace

int main() {
    try {
        const bool volume = campaign<VolumeCase>("Volume");
        const bool surface = campaign<SurfaceCase>("Surface");
        return volume && surface ? EXIT_SUCCESS : EXIT_FAILURE;
    } catch (const std::exception& error) {
        static_cast<void>(allocation_failure::disarm());
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
