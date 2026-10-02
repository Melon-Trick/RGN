#include <rgn/native_api.h>
#include <rgn/navigation/navigation.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <variant>
#include <vector>

namespace {

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

std::shared_ptr<rgn::NavigationChunk> makeChunk(rgn::Aabb bounds) {
    const auto built = rgn::Volume::empty(bounds, {1.0F, 0.0F, 100'000});
    if (!built)
        return {};
    auto chunk = std::make_shared<rgn::NavigationChunk>();
    if (!chunk->addVolume(built.volume))
        return {};
    return chunk;
}

class TimedAction final : public rgn::INavigationActionHandler {
public:
    bool begin(const rgn::NavigationActionContext&) noexcept override {
        return true;
    }

    rgn::NavigationActionStatus update(const rgn::NavigationActionContext& context,
                                       float) noexcept override {
        return context.elapsedSeconds >= 0.1F ? rgn::NavigationActionStatus::succeeded
                                              : rgn::NavigationActionStatus::running;
    }

    void cancel(const rgn::NavigationActionContext&) noexcept override {}
};

} // namespace

int main() {
    using namespace rgn;
    bool ok = true;

    NavigationWorldArchive archive;
    const auto firstChunk = makeChunk({{0.0F, 0.0F, 0.0F}, {8.0F, 8.0F, 8.0F}});
    const auto secondChunk = makeChunk({{8.0F, 0.0F, 0.0F}, {16.0F, 8.0F, 8.0F}});
    if (!firstChunk || !secondChunk)
        return EXIT_FAILURE;
    const auto generatedTopology =
        archive.addGeneratedChunks({{1, 512, firstChunk}, {2, 512, secondChunk}});
    ok &= require(generatedTopology && generatedTopology->chunks == 2
                      && generatedTopology->connections > 0,
                  "world archive must prepare generated chunks as one transaction");
    ok &= require(archive.addDelta({1, 1, {{2.0F, 2.0F, 2.0F}, {3.0F, 3.0F, 3.0F}}, {{2, 2, 2}}}),
                  "world archive must accept ordered local deltas");

    std::ostringstream encoded(std::ios::binary | std::ios::out);
    ok &= require(archive.serialize(encoded), "versioned world archive must serialize");
    const std::string archiveBytes = encoded.str();
    ok &= require(archiveBytes.size() >= 8 && archiveBytes.substr(0, 8) == "RGNWLD01",
                  "new world archives must use the RGN magic");
    std::istringstream archiveInput(archiveBytes, std::ios::binary | std::ios::in);
    auto restored = NavigationWorldArchive::deserialize(archiveInput);
    ok &= require(restored.has_value() && restored->chunks().size() == 2
                      && restored->deltas().size() == 1,
                  "world archive must round-trip with chunks and deltas");
    if (!restored)
        return EXIT_FAILURE;
    const auto deltaResult = restored->applyDeltas();
    ok &= require(deltaResult.deltasApplied == 1 && deltaResult.voxelsChanged == 1
                      && restored->chunks().front().data->primaryVolume()->occupied({2, 2, 2}),
                  "restored deltas must rebuild only their local region");

    std::string corrupted = archiveBytes;
    corrupted.back() = static_cast<char>(corrupted.back() ^ 0x7F);
    std::istringstream corruptInput(corrupted, std::ios::binary | std::ios::in);
    ok &= require(!NavigationWorldArchive::deserialize(corruptInput),
                  "archive checksum must reject corrupted navigation data");

    std::string legacyArchive = archiveBytes;
    legacyArchive.replace(0, 8, "BTSWLD01");
    std::istringstream previousArchiveInput(legacyArchive, std::ios::binary | std::ios::in);
    const auto previousArchive = NavigationWorldArchive::deserialize(previousArchiveInput);
    ok &= require(previousArchive && previousArchive->chunks().size() == 2
                      && previousArchive->deltas().size() == 1,
                  "pre-rename world archives must preserve chunks and deltas");
    legacyArchive.replace(0, 8, "BTSNAVW1");
    std::istringstream legacyArchiveInput(legacyArchive, std::ios::binary | std::ios::in);
    ok &= require(NavigationWorldArchive::deserialize(legacyArchiveInput).has_value(),
                  "legacy world archives must remain readable");

    auto runtimeEvents = std::make_shared<NavigationEventStream>(128);
    NavigationStreamingSystem streaming({4, 4'096, 0.0F}, runtimeEvents);
    ok &= require(restored->install(streaming),
                  "archive chunks must install into the unified streaming system");
    const auto invoker = streaming.addInvoker({8.0F, 4.0F, 4.0F}, 10.0F, 12.0F);
    ok &= require(invoker && streaming.update() && streaming.loaded(1) && streaming.loaded(2),
                  "installed archive chunks must stream through an invoker");
    const auto streamingEvents = runtimeEvents->drain();
    const auto countChunkPhase = [&](NavigationChunkEventPhase phase) {
        return std::count_if(
            streamingEvents.begin(), streamingEvents.end(), [&](const NavigationEvent& event) {
                const auto* chunk = std::get_if<NavigationChunkEvent>(&event.payload);
                return chunk && chunk->phase == phase;
            });
    };
    ok &= require(countChunkPhase(NavigationChunkEventPhase::registered) == 2
                      && countChunkPhase(NavigationChunkEventPhase::loaded) == 2,
                  "streaming lifecycle events must be typed and externally drainable");
    QueryOptions generatedOptions;
    generatedOptions.search.algorithm = SearchAlgorithm::aStar;
    generatedOptions.search.connectivity = 6;
    generatedOptions.postProcessing.shortcutPath = false;
    generatedOptions.hierarchy.enabled = false;
    const PathResult generatedPath =
        streaming.registry().findPath({0.5F, 0.5F, 0.5F}, {15.5F, 0.5F, 0.5F}, generatedOptions);
    ok &= require(generatedPath && generatedPath.path.portalTraversals.size() == 1,
                  "generated archive chunks must stream with baked portals");
    const auto chunkRoute =
        streaming.routeRegisteredChunks({1.0F, 1.0F, 1.0F}, {15.0F, 1.0F, 1.0F});
    ok &= require(chunkRoute && chunkRoute.nodes == std::vector<NavigationChunkId>({1, 2})
                      && chunkRoute.portals.size() == 1 && chunkRoute.portals.front().from == 1
                      && chunkRoute.portals.front().to == 2,
                  "global connectivity graph must route across streamed chunks");

    const auto portalLeft = makeChunk({{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}});
    const auto portalRight = makeChunk({{4.0F, 0.0F, 0.0F}, {8.0F, 4.0F, 4.0F}});
    if (!portalLeft || !portalRight)
        return EXIT_FAILURE;
    ChunkBoundaryVoxel directedBoundary;
    directedBoundary.spatialCode = spatialEncode({3, 0, 0});
    directedBoundary.volumeIndex = 0;
    directedBoundary.navigable = true;
    directedBoundary.boundaryFaces = boundaryFaceBit(BoundaryFace::maximumX);
    directedBoundary.adjacentChunkVoxels = {
        {portalRight->primaryVolume()->id(), spatialEncode({0, 0, 0})}};
    ok &= require(portalLeft->setBoundaryVoxels({directedBoundary}),
                  "streaming fixture must accept a directed boundary portal");

    NavigationStreamingSystem portalStreaming({2, 4'096, 0.0F});
    ok &= require(
        portalStreaming.registerChunk(
            {101,
             *portalLeft->bounds(),
             [portalLeft] {
                 // The loader is repeatable, so returning a shared copy is intentional.
                 return portalLeft; // NOLINT(performance-no-automatic-move)
             },
             256})
            && portalStreaming.registerChunk(
                {102,
                 *portalRight->bounds(),
                 [portalRight] {
                     return portalRight; // NOLINT(performance-no-automatic-move): repeatable loader
                 },
                 256}),
        "explicit-portal chunks must register");
    const auto portalInvoker = portalStreaming.addInvoker({4.0F, 0.5F, 0.5F}, 0.0F, 0.0F);
    ok &= require(portalInvoker && portalStreaming.update() && portalStreaming.loaded(101)
                      && portalStreaming.loaded(102),
                  "a boundary invoker must load both explicit-portal chunks");
    QueryOptions portalOptions;
    portalOptions.search.algorithm = SearchAlgorithm::aStar;
    portalOptions.search.connectivity = 6;
    portalOptions.postProcessing.shortcutPath = false;
    portalOptions.hierarchy.enabled = false;
    const PathResult streamedForward =
        portalStreaming.registry().findPath({0.5F, 0.5F, 0.5F}, {7.5F, 0.5F, 0.5F}, portalOptions);
    const PathResult streamedReverse =
        portalStreaming.registry().findPath({7.5F, 0.5F, 0.5F}, {0.5F, 0.5F, 0.5F}, portalOptions);
    ok &= require(
        streamedForward && streamedForward.path.portalTraversals.size() == 1
            && streamedForward.path.portalTraversals.front().portal.exit == Vec3{3.5F, 0.5F, 0.5F}
            && streamedForward.path.portalTraversals.front().portal.entry == Vec3{4.5F, 0.5F, 0.5F}
            && streamedReverse.status == PathStatus::noPath,
        "streaming must publish exact directed voxel portals, not AABB centers");

    const auto loadedPortalSnapshot = portalStreaming.registry().captureSnapshot();
    const std::uint64_t loadedPortalGeneration = portalStreaming.registry().generation();
    ok &= require(
        portalStreaming.updateInvoker({*portalInvoker, {1.0F, 0.5F, 0.5F}, 0.0F, 0.0F})
            && portalStreaming.update() && portalStreaming.loaded(101)
            && !portalStreaming.loaded(102)
            && portalStreaming.registry().generation() == loadedPortalGeneration + 1
            && portalStreaming.registry()
                       .findPath({0.5F, 0.5F, 0.5F}, {7.5F, 0.5F, 0.5F}, portalOptions)
                       .status
                   == PathStatus::invalidRequest
            && static_cast<bool>(loadedPortalSnapshot->findPath(
                {0.5F, 0.5F, 0.5F}, {7.5F, 0.5F, 0.5F}, portalOptions)),
        "chunk unload must remove live portals in one generation without mutating snapshots");

    const auto distantLeft = makeChunk({{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}});
    const auto distantRight = makeChunk({{8.0F, 0.0F, 0.0F}, {12.0F, 4.0F, 4.0F}});
    if (!distantLeft || !distantRight)
        return EXIT_FAILURE;
    ChunkBoundaryVoxel distantBoundary = directedBoundary;
    distantBoundary.adjacentChunkVoxels = {
        {distantRight->primaryVolume()->id(), spatialEncode({0, 0, 0})}};
    ok &= require(distantLeft->setBoundaryVoxels({distantBoundary}),
                  "distant portal fixture must be structurally valid");
    NavigationStreamingSystem guardedStreaming({2, 4'096, 0.0F});
    // NOLINTBEGIN(performance-no-automatic-move): loaders intentionally retain shared fixtures
    ok &= require(
        guardedStreaming.registerChunk(
            {201, *distantLeft->bounds(), [distantLeft] { return distantLeft; }, 256})
            && guardedStreaming.registerChunk(
                {202, *distantRight->bounds(), [distantRight] { return distantRight; }, 256})
            && guardedStreaming.addInvoker({6.0F, 1.0F, 1.0F}, 10.0F, 10.0F)
            && guardedStreaming.update() && guardedStreaming.stats().loadedChunks == 1
            && guardedStreaming.stats().failedLoadCount == 1
            && guardedStreaming.registry().volumeIds().size() == 1,
        "streaming must reject a boundary portal beyond its configured gap");
    // NOLINTEND(performance-no-automatic-move)

    const auto modifierVolume =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {12.0F, 6.0F, 3.0F}}, {1.0F, 0.0F, 100'000});
    if (!modifierVolume)
        return EXIT_FAILURE;
    NavigationModifierSystem modifiers;
    const auto modifier =
        modifiers.add({0, {{4.0F, 2.0F, 0.0F}, {8.0F, 4.0F, 3.0F}}, 15.0F, 1U, true});
    NavigationUsagePolicy policy;
    auto modifierFilter =
        std::make_shared<NavigationModifierQueryFilter>(modifiers.snapshot(), policy);
    QueryOptions modifiedQuery;
    modifiedQuery.search.algorithm = SearchAlgorithm::aStar;
    modifiedQuery.postProcessing.shortcutPath = false;
    modifiedQuery.policies.queryFilter = modifierFilter;
    const auto modifiedPath = NavigationPlanner::findPath(
        *modifierVolume.volume, {1.5F, 2.5F, 1.5F}, {10.5F, 2.5F, 1.5F}, modifiedQuery);
    bool detoured{};
    if (modifiedPath)
        for (const auto& point : modifiedPath.path.points)
            detoured = detoured || point.position.y < 2.0F || point.position.y >= 4.0F;
    ok &= require(modifier && modifiedPath && detoured,
                  "modifier cost must alter the selected route");
    const std::uint64_t modifierRevision = modifiers.revision();
    Path directPath;
    directPath.points = {{{1.5F, 2.5F, 1.5F}}, {{10.5F, 2.5F, 1.5F}}};
    auto changedModifier = modifiers.modifier(*modifier);
    if (!changedModifier)
        return EXIT_FAILURE;
    changedModifier->costMultiplier = 2.0F;
    ok &= require(modifiers.update(*changedModifier)
                      && modifiers.pathAffected(directPath, modifierRevision),
                  "modifier changes must invalidate intersecting paths");

    auto trace = std::make_shared<NavigationQueryDebugTrace>(10'000);
    QueryOptions traced;
    traced.search.algorithm = SearchAlgorithm::aStar;
    traced.execution.observer = trace;
    const auto tracedPath = NavigationPlanner::findPath(
        *modifierVolume.volume, {1.5F, 1.5F, 1.5F}, {10.5F, 4.5F, 1.5F}, traced);
    const auto expanded = trace->nodes();
    const auto debugFrame = NavigationDebugFrameBuilder::capture(
        *modifierVolume.volume, tracedPath ? &tracedPath.path : nullptr, expanded, 20'000);
    ok &= require(tracedPath && !expanded.empty() && !debugFrame.primitives.empty(),
                  "query traces must produce renderer-independent debug data");

    VolumeRegistry registry;
    ok &= require(registry.registerVolume(modifierVolume.volume),
                  "navigator fixture must register its world");
    NavigationQueryScheduler scheduler({2, 32}, runtimeEvents);
    NavigationNavigator navigator(registry, scheduler);
    NavigationMoveSettings moveSettings;
    moveSettings.replanCheckInterval = 0.01F;
    moveSettings.maximumQueryRuntime = std::chrono::seconds(2);
    const auto move =
        navigator.moveThrough({1.5F, 1.5F, 1.5F},
                              std::array<Vec3, 2>{{{8.5F, 1.5F, 1.5F}, {10.5F, 4.5F, 1.5F}}},
                              moveSettings);
    MovementState movement;
    movement.position = {1.5F, 1.5F, 1.5F};
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (navigator.state() == NavigationMoveState::awaitingPath
           && std::chrono::steady_clock::now() < deadline) {
        static_cast<void>(navigator.update(movement, 0.01F));
        std::this_thread::yield();
    }
    ok &= require(move && navigator.state() == NavigationMoveState::moving,
                  "navigator must consume asynchronous paths");
    modifierVolume.volume->setOccupied(Int3{0, 0, 0}, true);
    static_cast<void>(navigator.update(movement, 0.02F));
    const auto navigationEvents = navigator.drainEvents();
    ok &= require(std::any_of(navigationEvents.begin(),
                              navigationEvents.end(),
                              [](const auto& event) {
                                  return event.type == NavigationMoveEventType::replanning;
                              }),
                  "navigator must automatically replan after world revisions");
    static_cast<void>(navigator.cancel());
    const auto schedulerStats = scheduler.stats();
    ok &= require(schedulerStats.submitted > 0 && schedulerStats.queueHighWatermark > 0
                      && schedulerStats.totalExecutionNanoseconds > 0,
                  "scheduler must expose queue and execution telemetry");
    scheduler.shutdown();
    const auto queryEvents = runtimeEvents->drain();
    const auto hasQueryPhase = [&](NavigationQueryEventPhase phase) {
        return std::any_of(
            queryEvents.begin(), queryEvents.end(), [&](const NavigationEvent& event) {
                const auto* query = std::get_if<NavigationQueryEvent>(&event.payload);
                return query && query->phase == phase;
            });
    };
    ok &= require(hasQueryPhase(NavigationQueryEventPhase::submitted)
                      && hasQueryPhase(NavigationQueryEventPhase::started)
                      && hasQueryPhase(NavigationQueryEventPhase::finished),
                  "asynchronous query boundaries must publish lifecycle events");

    NavigationActionSystem actions;
    ok &= require(actions.registerHandler(NavAction::fromName("test.jump"),
                                          {[] { return std::make_unique<TimedAction>(); }, 1}),
                  "action handler must register with capacity");
    TransitionTraversal traversal;
    traversal.transition = 42;
    traversal.action = NavAction::fromName("test.jump");
    const auto execution = actions.begin(1, traversal, {});
    const auto blockedExecution = actions.begin(2, traversal, {});
    ok &= require(execution && !blockedExecution
                      && actions.update(*execution, {}, 0.1F) == NavigationActionStatus::succeeded
                      && actions.release(*execution),
                  "transition actions must reserve capacity and release it on completion");

    constexpr NavAction phaseShift = NavAction::fromName("test.phase-shift");
    ok &= require(
        actions.registerHandler(phaseShift, {[] { return std::make_unique<TimedAction>(); }, 1}),
        "application-defined action handlers must register by stable ID");
    traversal.transition = 43;
    traversal.action = phaseShift;
    const auto customExecution = actions.begin(3, traversal, {});
    ok &= require(customExecution
                      && actions.update(*customExecution, {}, 0.1F)
                             == NavigationActionStatus::succeeded
                      && actions.release(*customExecution),
                  "custom movement actions must execute without changing the core");

    QueryOptions noVertical;
    noVertical.search.algorithm = SearchAlgorithm::kinematicAStar;
    noVertical.kinematic.maximumPitchRadians = 0.0F;
    const auto verticalPath = NavigationPlanner::findPath(
        *modifierVolume.volume, {1.5F, 1.5F, 0.5F}, {1.5F, 1.5F, 2.5F}, noVertical);
    ok &= require(!verticalPath, "kinematic pitch constraints must reject infeasible climbs");

    Path movementPath;
    movementPath.points = {{{0.0F, 0.0F, 0.0F}}, {{10.0F, 0.0F, 0.0F}}};
    NavigationAgentProfile dynamicAgent;
    dynamicAgent.maximumAcceleration = 8.0F;
    dynamicAgent.maximumDeceleration = 12.0F;
    dynamicAgent.maximumJerk = 20.0F;
    MovementController movementController(dynamicAgent);
    MovementState dynamicState;
    dynamicState.position = {0.0F, 0.0F, 0.0F};
    const bool acceptedMovementPath = movementController.setPath(movementPath);
    const auto dynamicCommand = movementController.update(dynamicState, 0.1F);
    ok &= require(acceptedMovementPath && dynamicCommand.valid
                      && dynamicCommand.desiredJerk.length() <= 20.001F
                      && dynamicCommand.desiredAcceleration.length() <= 2.001F,
                  "movement output must obey acceleration jerk limits");

    const auto reachabilityVolume =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {5.0F, 5.0F, 5.0F}}, {1.0F, 0.0F, 10'000});
    if (!reachabilityVolume)
        return EXIT_FAILURE;
    const Int3 reachableSeed = *reachabilityVolume.volume->worldToVoxel({2.5F, 2.5F, 2.5F});
    for (int z = -1; z <= 1; ++z)
        for (int y = -1; y <= 1; ++y)
            for (int x = -1; x <= 1; ++x)
                if (x != 0 || y != 0 || z != 0)
                    reachabilityVolume.volume->setOccupied(reachableSeed + Int3{x, y, z}, true);
    const auto pruned = reachabilityVolume.volume->retainReachableFrom(
        std::array<Vec3, 1>{{{2.5F, 2.5F, 2.5F}}}, 0.0F, 10'000);
    ok &= require(pruned && pruned.reachableVoxelCount == 1 && pruned.prunedVoxelCount > 0,
                  "seed reachability must remove disconnected free space");

    TriangleSoup emptyGeometry;
    VolumeBuildSettings fullResolution;
    fullResolution.voxelSize = 0.5F;
    fullResolution.maximumVoxelCount = 100'000;
    const auto staged = VolumeBuilder{}.buildStaged(
        {{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}}, emptyGeometry, fullResolution, 4.0F);
    ok &= require(staged
                      && staged.lowResolution.volume->voxelSize()
                             > staged.fullResolution.volume->voxelSize(),
                  "staged builds must publish a coarse result before full resolution");

    RgnNavigationVolume* cVolume{};
    const RgnAabb cBounds{{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}};
    ok &= require(rgn_native_api_version() == 1
                      && rgn_navigation_volume_create_empty(cBounds, 1.0F, 64, &cVolume)
                             == RGN_NAVIGATION_SUCCESS
                      && cVolume,
                  "stable C ABI must create navigation volumes");
    const std::array<RgnInt3, 2> occupied{{{1, 1, 1}, {2, 2, 2}}};
    uint64_t changed{};
    ok &= require(cVolume
                      && rgn_navigation_volume_replace_occupied(
                             cVolume, &cBounds, occupied.data(), occupied.size(), &changed)
                             == RGN_NAVIGATION_SUCCESS
                      && changed == occupied.size(),
                  "stable C ABI must batch occupancy replacement");
    changed = 0;
    ok &= require(rgn_navigation_volume_replace_occupied(cVolume, &cBounds, nullptr, 0, &changed)
                          == RGN_NAVIGATION_SUCCESS
                      && changed == occupied.size(),
                  "empty C ABI replacement must clear its complete area");
    RgnNavigationPath* cPath{};
    ok &= require(cVolume
                      && rgn_navigation_find_path(
                             cVolume, {0.5F, 0.5F, 0.5F}, {3.5F, 3.5F, 3.5F}, 0.0F, &cPath)
                             == RGN_NAVIGATION_SUCCESS
                      && rgn_navigation_path_point_count(cPath) >= 2,
                  "stable C ABI must expose path queries for future bindings");
    rgn_navigation_path_destroy(cPath);
    rgn_navigation_volume_destroy(cVolume);

    const std::array<RgnTriangle, 2> cGroundTriangles{{
        {{-4.0F, -4.0F, 0.0F}, {4.0F, 4.0F, 0.0F}, {-4.0F, 4.0F, 0.0F}},
        {{-4.0F, -4.0F, 0.0F}, {4.0F, -4.0F, 0.0F}, {4.0F, 4.0F, 0.0F}},
    }};
    const RgnAabb cGroundBounds{{-4.0F, -4.0F, -1.0F}, {4.0F, 4.0F, 2.0F}};
    RgnGroundNavigationSettings cGroundSettings = RGN_GROUND_NAVIGATION_SETTINGS_INIT;
    RgnGroundNavigation* cGround{};
#if defined(RGN_HAS_GROUND)
    ok &= require(rgn_ground_navigation_create(cGroundTriangles.data(),
                                               cGroundTriangles.size(),
                                               &cGroundBounds,
                                               &cGroundSettings,
                                               &cGround)
                          == RGN_NAVIGATION_SUCCESS
                      && cGround,
                  "stable C ABI must build ground navigation");
    RgnGroundNavigationInfo cGroundInfo = RGN_GROUND_NAVIGATION_INFO_INIT;
    RgnNavigationPathQuery cGroundQuery = RGN_NAVIGATION_PATH_QUERY_INIT;
    cGroundQuery.start = {-3.0F, -3.0F, 0.0F};
    cGroundQuery.goal = {3.0F, 3.0F, 0.0F};
    cGroundQuery.agent_radius = 0.4F;
    cPath = nullptr;
    ok &= require(
        cGround && rgn_ground_navigation_get_info(cGround, &cGroundInfo) == RGN_NAVIGATION_SUCCESS
            && cGroundInfo.polygon_count > 0
            && rgn_ground_navigation_find_path(cGround, &cGroundQuery, &cPath)
                   == RGN_NAVIGATION_SUCCESS
            && rgn_navigation_path_point_count(cPath) >= 2,
        "stable C ABI must query Z-up ground navigation");
    RgnGroundDebugSnapshot* cGroundDebug{};
    RgnGroundDebugSnapshotInfo cGroundDebugInfo = RGN_GROUND_DEBUG_SNAPSHOT_INFO_INIT;
    RgnGroundDebugPolygon cGroundDebugPolygon = RGN_GROUND_DEBUG_POLYGON_INIT;
    ok &= require(
        rgn_ground_navigation_capture_debug(cGround, &cGroundDebug) == RGN_NAVIGATION_SUCCESS
            && cGroundDebug
            && rgn_ground_debug_snapshot_get_info(cGroundDebug, &cGroundDebugInfo)
                   == RGN_NAVIGATION_SUCCESS
            && cGroundDebugInfo.query_state == RGN_GROUND_DEBUG_QUERY_SUCCESS
            && cGroundDebugInfo.polygon_count > 0 && cGroundDebugInfo.corridor_polygon_count > 0
            && rgn_ground_debug_snapshot_get_polygon(cGroundDebug, 0, &cGroundDebugPolygon)
                   == RGN_NAVIGATION_SUCCESS
            && cGroundDebugPolygon.vertex_count >= 3,
        "stable C ABI must expose immutable ground debug geometry and query evidence");
    rgn_ground_debug_snapshot_destroy(cGroundDebug);
    rgn_navigation_path_destroy(cPath);
    rgn_ground_navigation_destroy(cGround);
#else
    ok &= require(rgn_ground_navigation_create(cGroundTriangles.data(),
                                               cGroundTriangles.size(),
                                               &cGroundBounds,
                                               &cGroundSettings,
                                               &cGround)
                          == RGN_NAVIGATION_NOT_SUPPORTED
                      && !cGround,
                  "minimal C ABI must report the disabled ground backend");
#endif

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
