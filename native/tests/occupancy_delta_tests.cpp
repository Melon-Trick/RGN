#include <beyond_the_stars/navigation/navigation.h>

#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <new>
#include <vector>

#include "allocation_failure.h"

namespace {

bool require(bool condition, const char* message) {
    if (condition)
        return true;
    std::cerr << "occupancy delta failure: " << message << '\n';
    return false;
}

struct ObservedVolume {
    std::array<bool, 512> occupied{};
    std::array<std::uint64_t, 8> masks{};
    std::array<float, 4> clearance{};
    beyond_the_stars::SvoStats stats;
};

ObservedVolume observe(const beyond_the_stars::Volume& volume) {
    ObservedVolume result;
    std::size_t index{};
    for (int z = 0; z < 8; ++z)
        for (int y = 0; y < 8; ++y)
            for (int x = 0; x < 8; ++x)
                result.occupied[index++] = volume.occupied({x, y, z});
    index = 0;
    for (int z = 0; z < 2; ++z)
        for (int y = 0; y < 2; ++y)
            for (int x = 0; x < 2; ++x)
                result.masks[index++] = volume.leafMask({x, y, z});
    for (int sample = 0; sample < 4; ++sample)
        result.clearance[static_cast<std::size_t>(sample)] =
            volume.clearance({sample + 1, sample + 1, sample + 1}, 4.0F);
    result.stats = volume.stats();
    return result;
}

bool identical(const ObservedVolume& first, const ObservedVolume& second) {
    return first.occupied == second.occupied && first.masks == second.masks
           && first.clearance == second.clearance && first.stats.revision == second.stats.revision
           && first.stats.occupiedVoxelCount == second.stats.occupiedVoxelCount
           && first.stats.occupiedNodesPerLayer == second.stats.occupiedNodesPerLayer
           && first.stats.fullHierarchyRebuildCount == second.stats.fullHierarchyRebuildCount
           && first.stats.incrementalHierarchyUpdateCount
                  == second.stats.incrementalHierarchyUpdateCount;
}

bool mutationFailureSweep(unsigned operation, bool shared) {
    using namespace beyond_the_stars;
    std::size_t failures{};
    for (std::size_t ordinal = 0; ordinal < 512; ++ordinal) {
        const auto built = Volume::empty({{0, 0, 0}, {8, 8, 8}}, {1.0F, 0.0F, 100'000});
        if (!built)
            return false;
        NavigationDynamicOcclusion obstacle(built.volume);
        const Int3 oldCell{2, 2, 2};
        const std::vector<Int3> destination{{5, 5, 5}};
        if (operation == 1)
            static_cast<void>(built.volume->setOccupied(oldCell, true));
        if (operation >= 2 && !obstacle.update({oldCell}))
            return false;
        const auto before = observe(*built.volume);
        const auto frozen = shared ? built.volume->immutableSnapshot() : nullptr;
        const auto mutate = [&] {
            if (operation == 0)
                return built.volume->setOccupied(oldCell, true);
            if (operation == 1)
                return built.volume->setOccupied(oldCell, false);
            if (operation == 2)
                return obstacle.update(destination);
            return obstacle.clear();
        };
        bool accepted{};
        allocation_failure::arm(ordinal);
        try {
            accepted = mutate();
        } catch (const std::bad_alloc&) {
            accepted = false;
        } catch (...) {
            static_cast<void>(allocation_failure::disarm());
            throw;
        }
        const bool injected = allocation_failure::disarm();
        if (injected) {
            ++failures;
            if (!require(!accepted && identical(before, observe(*built.volume)),
                         "refused mutation changed published occupancy/hierarchy/clearance")) {
                std::cerr << "operation=" << operation << " shared=" << shared
                          << " allocation=" << ordinal << '\n';
                return false;
            }
            if (operation >= 2
                && !require(obstacle.voxels().size() == 1 && obstacle.voxels().contains(oldCell),
                            "refused mutation changed occlusion ownership"))
                return false;
            if (!require(mutate(), "mutation cannot be retried after allocation failure"))
                return false;
        } else if (!require(accepted, "uninjected mutation must succeed"))
            return false;
        if (frozen && !require(identical(before, observe(*frozen)), "frozen generation changed"))
            return false;
        if (!require(built.volume->revision() == before.stats.revision + 1,
                     "successful mutation must publish exactly one revision")
            || !require(built.volume->occupied(oldCell) == (operation == 0),
                        "committed occupancy differs from requested change")
            || !require(built.volume->occupied(destination.front()) == (operation == 2),
                        "dynamic destination was not committed"))
            return false;
        if (!injected) {
            std::cout << "mutation_operation=" << operation << " shared=" << shared
                      << " refused_allocations=" << failures << '\n';
            return require(failures > 3, "mutation sweep missed fallible preparation stages");
        }
    }
    return require(false, "mutation allocation sweep exhausted its test bound");
}

} // namespace

int main() {
    using namespace beyond_the_stars;

    bool sweeps = true;
    for (unsigned operation = 0; operation < 4; ++operation) {
        sweeps &= mutationFailureSweep(operation, false);
        sweeps &= mutationFailureSweep(operation, true);
    }
    if (!sweeps)
        return EXIT_FAILURE;

    const auto built =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {8.0F, 8.0F, 8.0F}}, {1.0F, 0.0F, 100'000});
    if (!require(static_cast<bool>(built), "volume creation failed"))
        return EXIT_FAILURE;

    const Int3 coordinate{2, 2, 2};
    NavigationDynamicOcclusion first{built.volume};
    NavigationDynamicOcclusion second{built.volume};
    if (!require(first.update({coordinate}), "first dynamic source failed")
        || !require(second.update({coordinate}), "second dynamic source failed")
        || !require(built.volume->occupied(coordinate),
                    "overlapping dynamic sources were not composed"))
        return EXIT_FAILURE;

    const auto revisionWithTwoSources = built.volume->revision();
    const auto hierarchyWithTwoSources = built.volume->stats();
    const auto clearanceWithTwoSources = built.volume->clearanceFieldStats();
    if (!require(first.clear(), "first dynamic source did not clear")
        || !require(built.volume->occupied(coordinate),
                    "clearing one source removed another source")
        || !require(built.volume->revision() > revisionWithTwoSources,
                    "count-only dynamic mutation did not advance revision")
        || !require(built.volume->stats().incrementalHierarchyUpdateCount
                        == hierarchyWithTwoSources.incrementalHierarchyUpdateCount,
                    "count-only mutation unnecessarily updated hierarchy")
        || !require(built.volume->clearanceFieldStats().invalidationCount
                        == clearanceWithTwoSources.invalidationCount,
                    "count-only mutation unnecessarily invalidated clearance"))
        return EXIT_FAILURE;

    const auto frozenDynamic = built.volume->immutableSnapshot();
    if (!require(second.clear(), "second dynamic source did not clear")
        || !require(!built.volume->occupied(coordinate),
                    "last dynamic source did not release the voxel")
        || !require(frozenDynamic->occupied(coordinate),
                    "dynamic release leaked into an older snapshot")
        || !require(built.volume->stats().incrementalHierarchyUpdateCount
                        == hierarchyWithTwoSources.incrementalHierarchyUpdateCount + 1,
                    "effective release did not update hierarchy exactly once")
        || !require(built.volume->clearanceFieldStats().invalidationCount
                        > clearanceWithTwoSources.invalidationCount,
                    "effective release did not invalidate clearance"))
        return EXIT_FAILURE;

    if (!require(built.volume->setOccupied(coordinate, true), "static source failed")
        || !require(first.update({coordinate}), "dynamic source over static source failed")
        || !require(built.volume->setOccupied(coordinate, false), "static source did not clear")
        || !require(built.volume->occupied(coordinate),
                    "clearing static source removed dynamic occupancy"))
        return EXIT_FAILURE;

    if (!require(first.clear(), "overlapping dynamic source did not clear")
        || !require(!built.volume->occupied(coordinate),
                    "voxel remained occupied after every source cleared")
        || !require(built.volume->leafMask({0, 0, 0}) == 0,
                    "hierarchy did not commit the final release")
        || !require(built.volume->clearance(coordinate, 2.0F) > 0.0F,
                    "distance field did not commit the final release"))
        return EXIT_FAILURE;

    const auto stableRevision = built.volume->revision();
    const Aabb voxel = built.volume->voxelBounds(coordinate);
    if (!require(built.volume->setOccupied(voxel, false) == 0, "no-op batch reported a mutation")
        || !require(built.volume->revision() == stableRevision,
                    "no-op batch advanced the revision"))
        return EXIT_FAILURE;

    std::cout << "occupancy_delta=ok\n";
    return EXIT_SUCCESS;
}
