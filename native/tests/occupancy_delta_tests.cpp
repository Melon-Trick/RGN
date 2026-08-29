#include <beyond_the_stars/navigation/navigation.h>

#include <cstdlib>
#include <iostream>

namespace {

bool require(bool condition, const char* message) {
    if (condition) return true;
    std::cerr << "occupancy delta failure: " << message << '\n';
    return false;
}

} // namespace

int main() {
    using namespace beyond_the_stars;

    const auto built = Volume::empty(
        {{0.0F, 0.0F, 0.0F}, {8.0F, 8.0F, 8.0F}},
        {1.0F, 0.0F, 100'000});
    if (!require(static_cast<bool>(built), "volume creation failed"))
        return EXIT_FAILURE;

    const Int3 coordinate{2, 2, 2};
    NavigationDynamicOcclusion first{built.volume};
    NavigationDynamicOcclusion second{built.volume};
    if (!require(first.update({coordinate}),
                 "first dynamic source failed") ||
        !require(second.update({coordinate}),
                 "second dynamic source failed") ||
        !require(built.volume->occupied(coordinate),
                 "overlapping dynamic sources were not composed"))
        return EXIT_FAILURE;

    const auto revisionWithTwoSources = built.volume->revision();
    const auto hierarchyWithTwoSources = built.volume->stats();
    const auto clearanceWithTwoSources = built.volume->clearanceFieldStats();
    if (!require(first.clear(), "first dynamic source did not clear") ||
        !require(built.volume->occupied(coordinate),
                 "clearing one source removed another source") ||
        !require(built.volume->revision() > revisionWithTwoSources,
                 "count-only dynamic mutation did not advance revision") ||
        !require(built.volume->stats().incrementalHierarchyUpdateCount ==
                     hierarchyWithTwoSources.incrementalHierarchyUpdateCount,
                 "count-only mutation unnecessarily updated hierarchy") ||
        !require(built.volume->clearanceFieldStats().invalidationCount ==
                     clearanceWithTwoSources.invalidationCount,
                 "count-only mutation unnecessarily invalidated clearance"))
        return EXIT_FAILURE;

    const auto frozenDynamic = built.volume->immutableSnapshot();
    if (!require(second.clear(), "second dynamic source did not clear") ||
        !require(!built.volume->occupied(coordinate),
                 "last dynamic source did not release the voxel") ||
        !require(frozenDynamic->occupied(coordinate),
                 "dynamic release leaked into an older snapshot") ||
        !require(built.volume->stats().incrementalHierarchyUpdateCount ==
                     hierarchyWithTwoSources.incrementalHierarchyUpdateCount +
                         1,
                 "effective release did not update hierarchy exactly once") ||
        !require(built.volume->clearanceFieldStats().invalidationCount >
                     clearanceWithTwoSources.invalidationCount,
                 "effective release did not invalidate clearance"))
        return EXIT_FAILURE;

    if (!require(built.volume->setOccupied(coordinate, true),
                 "static source failed") ||
        !require(first.update({coordinate}),
                 "dynamic source over static source failed") ||
        !require(built.volume->setOccupied(coordinate, false),
                 "static source did not clear") ||
        !require(built.volume->occupied(coordinate),
                 "clearing static source removed dynamic occupancy"))
        return EXIT_FAILURE;

    if (!require(first.clear(), "overlapping dynamic source did not clear") ||
        !require(!built.volume->occupied(coordinate),
                 "voxel remained occupied after every source cleared") ||
        !require(built.volume->leafMask({0, 0, 0}) == 0,
                 "hierarchy did not commit the final release") ||
        !require(built.volume->clearance(coordinate, 2.0F) > 0.0F,
                 "distance field did not commit the final release"))
        return EXIT_FAILURE;

    const auto stableRevision = built.volume->revision();
    const Aabb voxel = built.volume->voxelBounds(coordinate);
    if (!require(built.volume->setOccupied(voxel, false) == 0,
                 "no-op batch reported a mutation") ||
        !require(built.volume->revision() == stableRevision,
                 "no-op batch advanced the revision"))
        return EXIT_FAILURE;

    std::cout << "occupancy_delta=ok\n";
    return EXIT_SUCCESS;
}
