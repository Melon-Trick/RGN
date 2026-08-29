#include <beyond_the_stars/navigation/navigation.h>

#include <cstdlib>
#include <iostream>
#include <memory>
#include <type_traits>
#include <utility>

namespace {

bool require(bool condition, const char* message) {
    if (condition) return true;
    std::cerr << "snapshot COW failure: " << message << '\n';
    return false;
}

} // namespace

int main() {
    using namespace beyond_the_stars;

    using SnapshotPointer = decltype(
        std::declval<const Volume&>().immutableSnapshot());
    static_assert(std::is_same_v<SnapshotPointer,
                                 std::shared_ptr<const Volume>>);
    static_assert(std::is_const_v<SnapshotPointer::element_type>);

    const auto built = Volume::empty(
        {{0.0F, 0.0F, 0.0F}, {8.0F, 8.0F, 8.0F}},
        {1.0F, 0.0F, 100'000});
    if (!require(static_cast<bool>(built), "volume creation failed"))
        return EXIT_FAILURE;

    const Int3 oldStatic{2, 2, 2};
    const Int3 newStatic{3, 3, 3};
    const Int3 oldDynamic{4, 4, 4};
    const Int3 newDynamic{5, 5, 5};

    if (!require(built.volume->setOccupied(oldStatic, true),
                 "initial static obstacle was not inserted"))
        return EXIT_FAILURE;

    NavigationDynamicOcclusion dynamicOcclusion{built.volume};
    if (!require(dynamicOcclusion.update({oldDynamic}),
                 "initial dynamic obstacle was not inserted"))
        return EXIT_FAILURE;

    const auto frozen = built.volume->immutableSnapshot();
    const auto frozenRevision = frozen->revision();
    const auto frozenStats = frozen->stats();
    const float frozenObstacleClearance = frozen->clearance(oldStatic, 8.0F);

    if (!require(built.volume->setOccupied(oldStatic, false),
                 "old static obstacle was not removed") ||
        !require(built.volume->setOccupied(newStatic, true),
                 "new static obstacle was not inserted") ||
        !require(dynamicOcclusion.update({newDynamic}),
                 "dynamic obstacle was not moved"))
        return EXIT_FAILURE;

    const auto frozenStatsAfterMutation = frozen->stats();
    if (!require(frozen->occupied(oldStatic),
                 "snapshot lost its static obstacle") ||
        !require(!frozen->occupied(newStatic),
                 "snapshot observed a later static obstacle") ||
        !require(frozen->occupied(oldDynamic),
                 "snapshot lost its dynamic obstacle") ||
        !require(!frozen->occupied(newDynamic),
                 "snapshot observed a later dynamic obstacle") ||
        !require(!built.volume->occupied(oldStatic),
                 "live volume retained its old static obstacle") ||
        !require(built.volume->occupied(newStatic),
                 "live volume lost its new static obstacle") ||
        !require(!built.volume->occupied(oldDynamic),
                 "live volume retained its old dynamic obstacle") ||
        !require(built.volume->occupied(newDynamic),
                 "live volume lost its new dynamic obstacle") ||
        !require(frozen->revision() == frozenRevision,
                 "snapshot revision changed after a live mutation") ||
        !require(frozenStatsAfterMutation.occupiedVoxelCount ==
                     frozenStats.occupiedVoxelCount &&
                     frozenStatsAfterMutation.leafCount ==
                         frozenStats.leafCount &&
                     frozenStatsAfterMutation.occupiedNodesPerLayer ==
                         frozenStats.occupiedNodesPerLayer,
                 "snapshot hierarchy changed after a live mutation") ||
        !require(frozenObstacleClearance == 0.0F &&
                     frozen->clearance(oldStatic, 8.0F) == 0.0F,
                 "snapshot clearance changed after a live mutation") ||
        !require(built.volume->clearance(oldStatic, 8.0F) > 0.0F,
                 "live clearance did not follow the new generation") ||
        !require(built.volume->revision() > frozenRevision,
                 "live revision did not advance"))
        return EXIT_FAILURE;

    const auto secondGeneration = built.volume->immutableSnapshot();
    if (!require(secondGeneration->occupied(newStatic) &&
                     secondGeneration->occupied(newDynamic),
                 "next generation did not capture the live state") ||
        !require(!secondGeneration->occupied(oldStatic) &&
                     !secondGeneration->occupied(oldDynamic),
                 "next generation retained stale obstacles"))
        return EXIT_FAILURE;

    const Int3 laterStatic{6, 6, 6};
    if (!require(built.volume->setOccupied(laterStatic, true),
                 "later static obstacle was not inserted"))
        return EXIT_FAILURE;
    if (!require(!frozen->occupied({6, 6, 6}) &&
                     !secondGeneration->occupied({6, 6, 6}),
                 "a later mutation leaked into an older generation"))
        return EXIT_FAILURE;

    std::cout << "snapshot_cow=ok\n";
    return EXIT_SUCCESS;
}
