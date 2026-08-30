#include <beyond_the_stars/navigation/navigation.h>

#include <charconv>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string_view>
#include <vector>

int main(int argc, char** argv) {
    using namespace beyond_the_stars;
    using Clock = std::chrono::steady_clock;

    std::size_t chunkCount = 256;
    std::size_t topologyWorkerCount{};
    if (argc > 3) return EXIT_FAILURE;
    const auto parseSize = [](const char* encoded,
                              std::size_t& result) noexcept {
        const std::string_view value{encoded};
        const auto parsed = std::from_chars(
            value.data(), value.data() + value.size(), result);
        // std::from_chars specifies a value-initialized errc for success even
        // though errc deliberately has no named zero enumerator.
        return parsed.ec == std::errc{} && // NOLINT(bugprone-invalid-enum-default-initialization)
               parsed.ptr == value.data() + value.size();
    };
    if (argc >= 2 && (!parseSize(argv[1], chunkCount) || chunkCount == 0))
        return EXIT_FAILURE;
    if (argc == 3 &&
        (!parseSize(argv[2], topologyWorkerCount) ||
         topologyWorkerCount >
             NavigationChunkBuildSettings::maximumWorkerCount))
        return EXIT_FAILURE;
    NavigationWorldArchive archive;
    std::vector<NavigationWorldChunkRecord> generatedChunks;
    generatedChunks.reserve(chunkCount);
    for (std::size_t index = 0; index < chunkCount; ++index) {
        const float x = static_cast<float>(index * 4);
        const auto built = Volume::empty(
            {{x, 0.0F, 0.0F}, {x + 4.0F, 4.0F, 4.0F}},
            {1.0F, 0.0F, 10'000});
        if (!built) return EXIT_FAILURE;
        auto chunk = std::make_shared<NavigationChunk>();
        if (!chunk->addVolume(built.volume))
            return EXIT_FAILURE;
        generatedChunks.push_back({index + 1, 4'096, std::move(chunk)});
    }
    NavigationChunkBuildSettings topologySettings;
    topologySettings.workerCount = topologyWorkerCount;
    const auto topologyStarted = Clock::now();
    const auto topologyStats = archive.addGeneratedChunks(
        std::move(generatedChunks), topologySettings);
    const double topologyMs = std::chrono::duration<double, std::milli>(
        Clock::now() - topologyStarted).count();
    if (!topologyStats || topologyStats->chunks != chunkCount)
        return EXIT_FAILURE;
    const std::size_t changedChunkIndex = chunkCount / 2;
    const auto changedBounds =
        archive.chunks()[changedChunkIndex].data->bounds();
    if (!changedBounds) return EXIT_FAILURE;
    const auto changedVolume = Volume::empty(
        *changedBounds, {1.0F, 0.0F, 10'000});
    if (!changedVolume) return EXIT_FAILURE;
    auto changedChunk = std::make_shared<NavigationChunk>();
    if (!changedChunk->addVolume(changedVolume.volume)) return EXIT_FAILURE;
    const auto incrementalStarted = Clock::now();
    const auto incrementalStats = archive.rebuildGeneratedChunks(
        {{archive.chunks()[changedChunkIndex].id, 4'096, changedChunk}},
        topologySettings);
    const double incrementalMs = std::chrono::duration<double, std::milli>(
        Clock::now() - incrementalStarted).count();
    if (!incrementalStats) return EXIT_FAILURE;

    std::vector<std::shared_ptr<NavigationChunk>> completeSources;
    completeSources.reserve(archive.chunks().size());
    for (const auto& record : archive.chunks())
        completeSources.push_back(record.data);
    const auto completeStarted = Clock::now();
    const NavigationChunkBuildResult completeRebuild =
        NavigationChunkBuilder::prepare(completeSources, topologySettings);
    const double completeMs = std::chrono::duration<double, std::milli>(
        Clock::now() - completeStarted).count();
    if (!completeRebuild) return EXIT_FAILURE;
    for (std::size_t index = 0; index < completeRebuild.chunks.size(); ++index) {
        std::ostringstream incrementalBytes(std::ios::binary | std::ios::out);
        std::ostringstream completeBytes(std::ios::binary | std::ios::out);
        if (!archive.chunks()[index].data->serialize(incrementalBytes) ||
            !completeRebuild.chunks[index]->serialize(completeBytes) ||
            incrementalBytes.str() != completeBytes.str())
            return EXIT_FAILURE;
    }
    const auto serializeStarted = Clock::now();
    std::ostringstream encoded(std::ios::binary | std::ios::out);
    if (!archive.serialize(encoded)) return EXIT_FAILURE;
    const double serializeMs = std::chrono::duration<double, std::milli>(
        Clock::now() - serializeStarted).count();
    const std::string bytes = encoded.str();
    const auto deserializeStarted = Clock::now();
    std::istringstream input(bytes, std::ios::binary | std::ios::in);
    const auto decoded = NavigationWorldArchive::deserialize(input);
    const double deserializeMs = std::chrono::duration<double, std::milli>(
        Clock::now() - deserializeStarted).count();
    if (!decoded || decoded->chunks().size() != chunkCount)
        return EXIT_FAILURE;

    constexpr std::size_t graphNodeCount = 256;
    std::vector<NavigationConnectivityNode> nodes;
    nodes.reserve(graphNodeCount);
    for (std::size_t index = 0; index < graphNodeCount; ++index) {
        const float x = static_cast<float>(index);
        nodes.push_back({index + 1,
                         {{x, 0.0F, 0.0F}, {x + 1.0F, 1.0F, 1.0F}}});
    }
    NavigationConnectivityGraph graph;
    const auto graphStarted = Clock::now();
    if (!graph.rebuild(nodes)) return EXIT_FAILURE;
    const double graphBuildMs = std::chrono::duration<double, std::milli>(
        Clock::now() - graphStarted).count();
    const auto routesStarted = Clock::now();
    std::uint64_t routeChecksum{};
    constexpr std::size_t routeCount = 1'000;
    for (std::size_t index = 0; index < routeCount; ++index) {
        const auto route = graph.route(
            {0.5F, 0.5F, 0.5F},
            {static_cast<float>(graphNodeCount) - 0.5F, 0.5F, 0.5F});
        if (!route) return EXIT_FAILURE;
        routeChecksum += route.nodes.size();
    }
    const double routesMs = std::chrono::duration<double, std::milli>(
        Clock::now() - routesStarted).count();

    std::vector<std::shared_ptr<Volume>> worldVolumes;
    std::vector<NavigationPortal> worldPortals;
    worldVolumes.reserve(graphNodeCount);
    worldPortals.reserve(graphNodeCount - 1);
    for (std::size_t index = 0; index < graphNodeCount; ++index) {
        const float x = static_cast<float>(index * 2);
        const auto volume = Volume::empty(
            {{x, 0.0F, 0.0F}, {x + 2.0F, 4.0F, 4.0F}},
            {1.0F, 0.0F, 256});
        if (!volume) return EXIT_FAILURE;
        if (!worldVolumes.empty())
            worldPortals.push_back(
                {worldVolumes.back()->id(), volume.volume->id(),
                 {x - 0.5F, 1.5F, 1.5F}, {x + 0.5F, 1.5F, 1.5F},
                 0.0F, index});
        worldVolumes.push_back(volume.volume);
    }
    VolumeRegistry explicitWorld;
    const auto worldPublishStarted = Clock::now();
    if (!explicitWorld.publishWorld(worldVolumes, worldPortals)) {
        std::cerr << "explicit world publication failed\n";
        return EXIT_FAILURE;
    }
    const double worldPublishMs = std::chrono::duration<double, std::milli>(
        Clock::now() - worldPublishStarted).count();
    const auto worldSnapshotStarted = Clock::now();
    const auto worldSnapshot = explicitWorld.captureSnapshot();
    const double worldSnapshotMs = std::chrono::duration<double, std::milli>(
        Clock::now() - worldSnapshotStarted).count();
    QueryOptions worldOptions;
    worldOptions.search.algorithm = SearchAlgorithm::aStar;
    worldOptions.search.connectivity = 6;
    worldOptions.postProcessing.shortcutPath = false;
    worldOptions.hierarchy.enabled = false;
    const auto worldRouteStarted = Clock::now();
    const PathResult worldRoute = worldSnapshot->findPath(
        {0.5F, 1.5F, 1.5F},
        {static_cast<float>(graphNodeCount * 2) - 0.5F, 1.5F, 1.5F},
        worldOptions);
    const double worldRouteMs = std::chrono::duration<double, std::milli>(
        Clock::now() - worldRouteStarted).count();
    if (!worldRoute ||
        worldRoute.path.portalTraversals.size() != graphNodeCount - 1) {
        std::cerr << "explicit world route failed: status="
                  << static_cast<int>(worldRoute.status)
                  << " portals=" << worldRoute.path.portalTraversals.size()
                  << " message=" << worldRoute.message << '\n';
        return EXIT_FAILURE;
    }

    NavigationModifierSystem modifiers;
    constexpr std::size_t modifierSide = 64;
    for (std::size_t y = 0; y < modifierSide; ++y)
        for (std::size_t x = 0; x < modifierSide; ++x) {
            const Vec3 minimum{static_cast<float>(x),
                               static_cast<float>(y), 0.0F};
            if (!modifiers.add(
                    {0, {minimum, minimum + Vec3{0.75F, 0.75F, 1.0F}},
                     2.0F, 1U, true}))
                return EXIT_FAILURE;
        }
    const auto snapshotStarted = Clock::now();
    const auto modifierSnapshot = modifiers.snapshot();
    const double modifierSnapshotMs =
        std::chrono::duration<double, std::milli>(
            Clock::now() - snapshotStarted).count();
    const auto lookupsStarted = Clock::now();
    float costChecksum{};
    constexpr std::size_t lookupCount = 100'000;
    for (std::size_t index = 0; index < lookupCount; ++index) {
        const float x = static_cast<float>(index % modifierSide) + 0.25F;
        const float y = static_cast<float>(
            (index / modifierSide) % modifierSide) + 0.25F;
        costChecksum += modifierSnapshot->costMultiplierAt({x, y, 0.5F});
    }
    const double modifierLookupsMs =
        std::chrono::duration<double, std::milli>(
            Clock::now() - lookupsStarted).count();

    std::cout << "archive_chunks=" << chunkCount << '\n'
              << "chunk_topology_boundary_voxels="
              << topologyStats->boundaryVoxels << '\n'
              << "chunk_topology_connections="
              << topologyStats->connections << '\n'
              << "chunk_topology_spatial_buckets="
              << topologyStats->spatialBuckets << '\n'
              << "chunk_topology_candidate_pairs="
              << topologyStats->candidatePairsTested << '\n'
              << "chunk_topology_workers="
              << topologyStats->workersUsed << '\n'
              << "chunk_topology_naive_pairs="
              << topologyStats->boundaryVoxels *
                     topologyStats->boundaryVoxels << '\n'
              << "chunk_topology_build_ms=" << topologyMs << '\n'
              << "chunk_incremental_rebuilt="
              << incrementalStats->chunksRebuilt << '\n'
              << "chunk_incremental_evaluated="
              << incrementalStats->chunksEvaluated << '\n'
              << "chunk_incremental_reused="
              << incrementalStats->chunksReused << '\n'
              << "chunk_incremental_candidate_pairs="
              << incrementalStats->candidatePairsTested << '\n'
              << "chunk_incremental_build_ms=" << incrementalMs << '\n'
              << "chunk_complete_rebuild_ms=" << completeMs << '\n'
              << "chunk_incremental_speedup="
              << completeMs / incrementalMs << '\n'
              << "archive_bytes=" << bytes.size() << '\n'
              << "archive_serialize_ms=" << serializeMs << '\n'
              << "archive_deserialize_ms=" << deserializeMs << '\n'
              << "graph_nodes=" << graphNodeCount << '\n'
              << "graph_build_ms=" << graphBuildMs << '\n'
              << "graph_routes=" << routeCount << '\n'
              << "graph_routes_ms=" << routesMs << '\n'
              << "graph_checksum=" << routeChecksum << '\n'
              << "explicit_world_volumes=" << worldVolumes.size() << '\n'
              << "explicit_world_portals=" << worldPortals.size() << '\n'
              << "explicit_world_publish_ms=" << worldPublishMs << '\n'
              << "explicit_world_snapshot_ms=" << worldSnapshotMs << '\n'
              << "explicit_world_route_ms=" << worldRouteMs << '\n'
              << "modifiers=" << modifierSnapshot->volumes().size() << '\n'
              << "modifier_snapshot_ms=" << modifierSnapshotMs << '\n'
              << "modifier_lookups=" << lookupCount << '\n'
              << "modifier_lookups_ms=" << modifierLookupsMs << '\n'
              << "modifier_checksum=" << costChecksum << '\n';
    return costChecksum > 0.0F && routeChecksum > 0
               ? EXIT_SUCCESS
               : EXIT_FAILURE;
}
