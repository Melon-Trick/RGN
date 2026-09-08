#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_state.h>
#include <beyond_the_stars/engine/temporary_obstacle_publication.h>
#include <beyond_the_stars/navigation/foundation/navigation_shape.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <array>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <new>
#include <utility>

#include "allocation_failure.h"

namespace {
using namespace beyond_the_stars;
using namespace beyond_the_stars::engine_detail;

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

bool publicationSweep(bool remove, bool alias) {
    for (std::size_t ordinal = 0; ordinal < 1'024; ++ordinal) {
        NavigationEngineState state(NavigationEngineSettings{});
        std::array<std::shared_ptr<Volume>, 2> volumes;
        for (std::size_t index = 0; index < volumes.size(); ++index) {
            const float offset = static_cast<float>(index) * 4;
            const auto built =
                alias && index == 1
                    ? BuildResult{volumes[0], BuildError::none, {}}
                    : Volume::empty({{offset, 0, 0}, {offset + 8, 8, 8}}, {1, 0, 1'024});
            if (!built)
                return false;
            volumes[index] = built.volume;
            RegionBinding binding;
            binding.mutableVolume = built.volume;
            binding.authoritativeBounds = built.volume->volumeBounds();
            const auto region = state.regions.insert(std::move(binding));
            if (!region)
                return false;
            state.liveRegions.push_back(*region);
        }
        TemporaryObstacleRecord obstacle;
        const Aabb original{{5, 2, 2}, {6, 3, 3}};
        const Aabb destination{{6, 2, 2}, {7, 3, 3}};
        if (!TemporaryObstaclePublication::replace(state, obstacle, original, true))
            return false;
        obstacle.bounds = original;
        obstacle.integrated = true;
        const std::array revisions{volumes[0]->revision(), volumes[1]->revision()};
        allocation_failure::arm(0);
        const bool changed = TemporaryObstaclePublication::replace(state, obstacle, original, true);
        const bool allocated = allocation_failure::disarm();
        if (!require(!changed && !allocated && volumes[0]->revision() == revisions[0]
                         && volumes[1]->revision() == revisions[1],
                     "unchanged obstacle must preserve revisions without allocation"))
            return false;
        const std::array frozen{volumes[0]->immutableSnapshot(), volumes[1]->immutableSnapshot()};
        bool rejected{};
        allocation_failure::arm(ordinal);
        try {
            static_cast<void>(
                TemporaryObstaclePublication::replace(state, obstacle, destination, !remove));
        } catch (const std::bad_alloc&) {
            rejected = true;
        } catch (...) {
            static_cast<void>(allocation_failure::disarm());
            throw;
        }
        const bool injected = allocation_failure::disarm();
        if (injected) {
            bool intact = rejected && obstacle.volumeOcclusions.size() == 2;
            for (std::size_t index = 0; index < volumes.size(); ++index) {
                const auto oldCell = volumes[index]->worldToVoxel({5.5F, 2.5F, 2.5F});
                const auto newCell = volumes[index]->worldToVoxel({6.5F, 2.5F, 2.5F});
                intact &= oldCell && newCell && volumes[index]->occupied(*oldCell)
                          && !volumes[index]->occupied(*newCell)
                          && volumes[index]->revision() == revisions[index];
            }
            if (!require(intact,
                         "refused obstacle publication changed a Volume or lost ownership")) {
                std::cerr << "remove=" << remove << " allocation=" << ordinal << '\n';
                return false;
            }
            static_cast<void>(
                TemporaryObstaclePublication::replace(state, obstacle, destination, !remove));
        }
        for (std::size_t index = 0; index < volumes.size(); ++index) {
            const auto oldCell = volumes[index]->worldToVoxel({5.5F, 2.5F, 2.5F});
            const auto newCell = volumes[index]->worldToVoxel({6.5F, 2.5F, 2.5F});
            if (!require(oldCell && newCell && !volumes[index]->occupied(*oldCell)
                             && volumes[index]->occupied(*newCell) == !remove
                             && volumes[index]->revision() == revisions[index] + 1
                             && frozen[index]->occupied(*oldCell)
                             && !frozen[index]->occupied(*newCell),
                         "obstacle commit/retry must publish one coherent revision per Volume"))
                return false;
        }
        if (!injected) {
            std::cout << "obstacle_remove=" << remove << " alias=" << alias
                      << " refused_allocations=" << ordinal << '\n';
            return require(ordinal > 8, "obstacle sweep missed fallible preparation");
        }
    }
    return require(false, "obstacle sweep exhausted its allocation bound");
}

bool observationFailureSweep(bool fresh) {
    for (std::size_t ordinal = 0; ordinal < 1'024; ++ordinal) {
        NavigationEngineSettings settings;
        settings.temporaryObstacles.stationarySeconds = 1;
        NavigationEngine engine(settings);
        if (!engine.buildVolume(TriangleSoup{}, {{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024}))
            return false;
        NavigationTemporaryObstacleObservation observation{1, {{2, 2, 2}, {3, 3, 3}}, 0, 0.25F};
        if (!fresh
            && engine.observeTemporaryObstacle(observation)
                   != NavigationTemporaryObstacleState::observing)
            return false;
        observation.deltaSeconds = fresh ? 1.0F : 0.75F;
        bool rejected{};
        allocation_failure::arm(ordinal);
        try {
            static_cast<void>(engine.observeTemporaryObstacle(observation));
        } catch (const std::bad_alloc&) {
            rejected = true;
        } catch (...) {
            static_cast<void>(allocation_failure::disarm());
            throw;
        }
        const bool injected = allocation_failure::disarm();
        if (injected) {
            observation.deltaSeconds = 0;
            const bool retained = fresh ? !engine.removeTemporaryObstacle(observation.id)
                                        : engine.observeTemporaryObstacle(observation)
                                              == NavigationTemporaryObstacleState::observing;
            if (!require(rejected && engine.runtimeStats().localInvalidations == 0 && retained,
                         "failed promotion changed observation metadata or invalidated routes"))
                return false;
            observation.deltaSeconds = fresh ? 1.0F : 0.75F;
            if (!require(engine.observeTemporaryObstacle(observation)
                             == NavigationTemporaryObstacleState::integrated,
                         "failed promotion cannot be retried"))
                return false;
        }
        if (!require(engine.removeTemporaryObstacle(observation.id),
                     "integrated obstacle must retain a removable record"))
            return false;
        if (!injected) {
            std::cout << "observation_fresh=" << fresh << " refused_allocations=" << ordinal
                      << '\n';
            return require(ordinal > 8, "observation sweep missed fallible promotion");
        }
    }
    return require(false, "observation sweep exhausted its allocation bound");
}

bool regionReconciliation() {
    NavigationEngineState state(NavigationEngineSettings{});
    const auto first = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024});
    const auto second = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024});
    const auto replacement = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024});
    if (!first || !second || !replacement)
        return false;
    const auto bindingFor = [](const auto& volume) {
        RegionBinding binding;
        binding.mutableVolume = volume;
        binding.authoritativeBounds = volume->volumeBounds();
        return binding;
    };
    const auto firstRegion = state.regions.insert(bindingFor(first.volume));
    if (!firstRegion)
        return false;
    state.liveRegions.push_back(*firstRegion);
    TemporaryObstacleRecord obstacle;
    obstacle.bounds = {{2, 2, 2}, {3, 3, 3}};
    static_cast<void>(
        TemporaryObstaclePublication::replace(state, obstacle, obstacle.bounds, true));
    obstacle.integrated = true;
    const auto secondRegion = state.regions.insert(bindingFor(second.volume));
    if (!secondRegion)
        return false;
    state.liveRegions.push_back(*secondRegion);
    bool ok =
        require(TemporaryObstaclePublication::replace(state, obstacle, obstacle.bounds, true)
                    && first.volume->occupied({2, 2, 2}) && second.volume->occupied({2, 2, 2}),
                "unchanged obstacle must populate a newly registered Volume");
    if (!state.regions.replace(*firstRegion, bindingFor(replacement.volume)))
        return false;
    ok &= require(TemporaryObstaclePublication::replace(state, obstacle, obstacle.bounds, true)
                      && !first.volume->occupied({2, 2, 2})
                      && replacement.volume->occupied({2, 2, 2}),
                  "same-handle Volume replacement must transfer ownership");
    if (!state.regions.erase(*secondRegion))
        return false;
    ok &= require(TemporaryObstaclePublication::replace(state, obstacle, obstacle.bounds, true)
                      && !second.volume->occupied({2, 2, 2})
                      && replacement.volume->occupied({2, 2, 2}),
                  "removed region must release its obstacle even if its Volume stays alive");
    static_cast<void>(
        TemporaryObstaclePublication::replace(state, obstacle, obstacle.bounds, false));
    return ok && require(!replacement.volume->occupied({2, 2, 2}), "final owner did not release");
}

bool extremeShapeBounds() {
    const auto built = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1, 0, 1'024});
    if (!built)
        return false;
    NavigationDynamicOcclusion owner(built.volume);
    if (!owner.update({{2, 2, 2}}))
        return false;
    const auto revision = built.volume->revision();
    bool ok =
        require(!owner.updateShape(NavigationShape::orientedBox({1.0e30F, 1.0e30F, 1.0e30F}))
                    && built.volume->occupied({2, 2, 2}) && built.volume->revision() == revision,
                "non-finite derived bounds must not clear the previous shape");
    NavigationTransform farAway;
    farAway.translation = {1.0e30F, 1.0e30F, 1.0e30F};
    ok &= require(owner.updateShape(NavigationShape::sphere(1), farAway) && owner.voxels().empty()
                      && !built.volume->occupied({2, 2, 2}),
                  "finite distant shapes must clip before integer coordinate conversion");
    return ok;
}
} // namespace

int main() {
    bool ok = publicationSweep(false, false);
    ok &= publicationSweep(true, false);
    ok &= publicationSweep(false, true);
    ok &= publicationSweep(true, true);
    ok &= observationFailureSweep(false);
    ok &= observationFailureSweep(true);
    ok &= regionReconciliation();
    ok &= extremeShapeBounds();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
