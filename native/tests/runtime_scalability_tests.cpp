#include <BeyondTheStars/Navigation/Navigation.h>

#include <atomic>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <vector>

namespace {
bool require(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}

std::shared_ptr<beyond_the_stars::NavigationChunk> makeChunk(
    beyond_the_stars::Aabb bounds) {
    const auto built = beyond_the_stars::Volume::empty(
        bounds, {1.0F, 0.0F, 1'000'000});
    if (!built) return {};
    auto chunk = std::make_shared<beyond_the_stars::NavigationChunk>();
    if (!chunk->addVolume(built.volume)) return {};
    return chunk;
}
}

int main() {
    using namespace beyond_the_stars;
    bool ok = true;

    const auto built = Volume::empty(
        {{0.0F, 0.0F, 0.0F}, {16.0F, 8.0F, 8.0F}},
        {1.0F, 0.0F, 16'384});
    if (!built) return EXIT_FAILURE;
    const SvoStats before = built.volume->stats();
    ok &= require(built.volume->setOccupied(Int3{7, 3, 3}, true),
                  "single-voxel mutation must be accepted");
    const SvoStats after = built.volume->stats();
    ok &= require(after.fullHierarchyRebuildCount ==
                      before.fullHierarchyRebuildCount &&
                      after.incrementalHierarchyUpdateCount ==
                          before.incrementalHierarchyUpdateCount + 1 &&
                      after.lastIncrementalHierarchyNodesTouched > 0 &&
                      after.lastIncrementalHierarchyNodesTouched <
                          after.occupiedVoxelCount + 32,
                  "local mutations must update only their hierarchy ancestry");
    built.volume->setOccupied(Int3{7, 3, 3}, false);

    const auto chunkVolume = Volume::empty(
        {{0.0F, 0.0F, 0.0F}, {8.0F, 8.0F, 8.0F}},
        {1.0F, 0.0F, 4'096});
    NavigationChunk rebuiltChunk;
    if (!chunkVolume || !rebuiltChunk.addVolume(chunkVolume.volume))
        return EXIT_FAILURE;
    const auto chunkBefore = chunkVolume.volume->stats();
    const std::array<Int3, 1> replacement{{{2, 2, 2}}};
    const auto chunkUpdate = rebuiltChunk.replaceOccupied(
        {{2.0F, 2.0F, 2.0F}, {3.0F, 3.0F, 3.0F}}, replacement);
    const auto chunkAfter = chunkVolume.volume->stats();
    ok &= require(chunkUpdate.volumesTouched == 1 &&
                      chunkUpdate.voxelsChanged == 1 &&
                      chunkUpdate.hierarchyNodesTouched > 0 &&
                      chunkAfter.fullHierarchyRebuildCount ==
                          chunkBefore.fullHierarchyRebuildCount,
                  "chunk reconstruction must replace only local occupancy ancestry");

    VolumeRegistry registry;
    ok &= require(registry.registerVolume(built.volume),
                  "snapshot fixture volume must register");
    const auto snapshot = registry.captureSnapshot();
    ok &= require(snapshot && snapshot->volumeCount() == 1,
                  "registry must produce a concrete immutable snapshot");
    built.volume->setOccupied(
        {{7.0F, 0.0F, 0.0F}, {8.0F, 8.0F, 8.0F}}, true);
    QueryOptions direct;
    direct.postProcessing.shortcutPath = false;
    const auto frozenPath = snapshot->findPath(
        {1.5F, 3.5F, 3.5F}, {14.5F, 3.5F, 3.5F}, direct);
    const auto livePath = registry.findPath(
        {1.5F, 3.5F, 3.5F}, {14.5F, 3.5F, 3.5F}, direct);
    ok &= require(static_cast<bool>(frozenPath) && !livePath,
                  "snapshot queries must remain isolated from later world mutations");

    NavigationQueryScheduler scheduler({2, 16});
    AsyncNavigationQuery async;
    async.snapshot = snapshot;
    async.start = {1.5F, 3.5F, 3.5F};
    async.goal = {14.5F, 3.5F, 3.5F};
    async.maximumRuntime = std::chrono::seconds(2);
    const auto completed = scheduler.submit(async);
    ok &= require(completed.valid() && completed.waitFor(std::chrono::seconds(3)) &&
                      completed.state() == NavigationQueryState::succeeded &&
                      completed.result().has_value() &&
                      static_cast<bool>(*completed.result()),
                  "asynchronous snapshot query must complete through the scheduler");
    QueryOptions preCancelled;
    auto cancellation = std::make_shared<std::atomic_bool>(true);
    preCancelled.execution.cancellationFlag = cancellation;
    ok &= require(snapshot->findPath(async.start, async.goal, preCancelled).status ==
                      PathStatus::cancelled,
                  "cooperative cancellation must stop a query before expansion");
    QueryOptions expired;
    expired.execution.deadline = std::chrono::steady_clock::now() -
                       std::chrono::milliseconds(1);
    ok &= require(snapshot->findPath(async.start, async.goal, expired).status ==
                      PathStatus::timedOut,
                  "expired query deadlines must fail before consuming search budget");
    const auto cancelled = scheduler.submit(async);
    const bool cancellationRequested = cancelled.cancel();
    ok &= require(cancellationRequested &&
                      cancelled.waitFor(std::chrono::seconds(3)) &&
                      (cancelled.state() == NavigationQueryState::cancelled ||
                       cancelled.state() == NavigationQueryState::succeeded),
                  "cancellation must be race-safe even when a short query already started");
    scheduler.shutdown();

    NavigationStreamingSystem streaming({2, 1'024});
    ok &= require(streaming.registerChunk(
                      {1, {{0.0F, 0.0F, 0.0F}, {8.0F, 8.0F, 8.0F}},
                       [] { return makeChunk(
                           {{0.0F, 0.0F, 0.0F}, {8.0F, 8.0F, 8.0F}}); }, 256}) &&
                      streaming.registerChunk(
                      {2, {{20.0F, 0.0F, 0.0F}, {28.0F, 8.0F, 8.0F}},
                       [] { return makeChunk(
                           {{20.0F, 0.0F, 0.0F}, {28.0F, 8.0F, 8.0F}}); }, 256}),
                  "streaming descriptors must register without loading data");
    const auto invoker = streaming.addInvoker({4.0F, 4.0F, 4.0F}, 1.0F, 3.0F);
    ok &= require(invoker && streaming.update() && streaming.loaded(1) &&
                      !streaming.loaded(2),
                  "invoker must load only its local navigation chunk");
    ok &= require(streaming.updateInvoker(
                      {*invoker, {24.0F, 4.0F, 4.0F}, 1.0F, 3.0F}) &&
                      streaming.update() && !streaming.loaded(1) &&
                      streaming.loaded(2) &&
                      streaming.stats().loadCount == 2 &&
                      streaming.stats().unloadCount == 1,
                  "moving invoker must page chunks in and out automatically");

    const auto kinematicVolume = Volume::empty(
        {{0.0F, 0.0F, 0.0F}, {20.0F, 10.0F, 3.0F}},
        {1.0F, 0.0F, 100'000});
    if (!kinematicVolume) return EXIT_FAILURE;
    kinematicVolume.volume->setOccupied(
        {{8.0F, 2.0F, 0.0F}, {9.0F, 7.0F, 3.0F}}, true);
    QueryOptions kinematicOptions;
    kinematicOptions.search.algorithm = SearchAlgorithm::kinematicAStar;
    kinematicOptions.kinematic.initialDirection = {1.0F, 0.0F, 0.0F};
    kinematicOptions.kinematic.minimumTurningRadius = 1.0F;
    kinematicOptions.search.maximumExpandedNodes = 100'000;
    const auto constrained = NavigationKinematicAStar{}.find(
        *kinematicVolume.volume, {1.5F, 4.5F, 1.5F},
        {18.5F, 4.5F, 1.5F}, kinematicOptions);
    ok &= require(constrained && constrained.path.points.size() > 2,
                  "kinematic state lattice must find a followable obstacle detour");
    if (constrained) {
        Vec3 previousDirection =
            kinematicOptions.kinematic.initialDirection.normalized();
        for (std::size_t index = 1; index < constrained.path.points.size(); ++index) {
            const Vec3 segment = (constrained.path.points[index].position -
                                  constrained.path.points[index - 1].position).normalized();
            const float angle = std::acos(std::clamp(
                dot(previousDirection, segment), -1.0F, 1.0F));
            const float length = distance(
                constrained.path.points[index - 1].position,
                constrained.path.points[index].position);
            ok &= require(
                angle <= length /
                             kinematicOptions.kinematic.minimumTurningRadius +
                             1.0e-4F,
                           "every kinematic transition must respect the turning radius");
            previousDirection = segment;
        }
    }

    const auto reverseVolume = Volume::empty(
        {{0.0F, 0.0F, 0.0F}, {10.0F, 5.0F, 5.0F}},
        {1.0F, 0.0F, 8'192});
    if (!reverseVolume) return EXIT_FAILURE;
    for (int x = 0; x < 10; ++x)
        for (int y = 0; y < 5; ++y)
            for (int z = 0; z < 5; ++z)
                if (y != 2 || z != 2)
                    reverseVolume.volume->setOccupied(Int3{x, y, z}, true);
    QueryOptions reverse = kinematicOptions;
    reverse.kinematic.minimumTurningRadius = 2.0F;
    const auto forwardOnly = NavigationKinematicAStar{}.find(
        *reverseVolume.volume, {8.5F, 2.5F, 2.5F},
        {1.5F, 2.5F, 2.5F}, reverse);
    ok &= require(
        !forwardOnly,
        "forward-only kinematic search must reject an unavoidable reverse");

    reverse.kinematic.allowReverse = true;
    const auto reversed = NavigationKinematicAStar{}.find(
        *reverseVolume.volume, {8.5F, 2.5F, 2.5F},
        {1.5F, 2.5F, 2.5F}, reverse);
    ok &= require(reversed && reversed.path.points.size() >= 2 &&
                      reversed.path.points.front().facingDirection.x > 0.9F &&
                      (reversed.path.points[1].position -
                       reversed.path.points[0].position).x < 0.0F,
                   "reverse kinematic paths must preserve facing separately from motion");

    reverse.kinematic.requireGoalDirection = true;
    reverse.kinematic.goalDirection = {1.0F, 0.0F, 0.0F};
    reverse.kinematic.goalDirectionToleranceRadians = 0.01F;
    const auto matchingGoalHeading = NavigationKinematicAStar{}.find(
        *reverseVolume.volume, {8.5F, 2.5F, 2.5F},
        {1.5F, 2.5F, 2.5F}, reverse);
    ok &= require(
        static_cast<bool>(matchingGoalHeading),
        "reverse kinematic search must accept a matching terminal heading");

    reverse.kinematic.goalDirection = {-1.0F, 0.0F, 0.0F};
    const auto incompatibleGoalHeading = NavigationKinematicAStar{}.find(
        *reverseVolume.volume, {8.5F, 2.5F, 2.5F},
        {1.5F, 2.5F, 2.5F}, reverse);
    ok &= require(
        !incompatibleGoalHeading,
        "kinematic search must reject an unreachable terminal heading");
    reverse.kinematic.requireGoalDirection = false;

    const auto reverseTurningVolume = Volume::empty(
        {{0.0F, 0.0F, 0.0F}, {10.0F, 10.0F, 5.0F}},
        {1.0F, 0.0F, 8'192});
    if (!reverseTurningVolume) return EXIT_FAILURE;
    reverse.kinematic.minimumTurningRadius = 1.5F;
    const auto reverseTurn = NavigationKinematicAStar{}.find(
        *reverseTurningVolume.volume, {5.5F, 5.5F, 2.5F},
        {3.5F, 7.5F, 2.5F}, reverse);
    if (reverseTurn && reverseTurn.path.points.size() >= 2) {
        const Vec3 movement =
            (reverseTurn.path.points[1].position -
             reverseTurn.path.points[0].position).normalized();
        ok &= require(dot(movement,
                          reverseTurn.path.points[1].facingDirection) < -0.9F,
                      "reverse kinematic transitions must support steering");
    } else {
        ok &= require(false,
                      "reverse kinematic steering fixture must find a path");
    }

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
