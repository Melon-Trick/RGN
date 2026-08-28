#include <BeyondTheStars/BeyondTheStars.h>

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <vector>

int main() {
    using namespace beyond_the_stars;
    using Clock = std::chrono::steady_clock;

    constexpr std::size_t chunkCount = 32;
    NavigationWorldArchive archive;
    for (std::size_t index = 0; index < chunkCount; ++index) {
        const float x = static_cast<float>(index * 4);
        const auto built = Volume::empty(
            {{x, 0.0F, 0.0F}, {x + 4.0F, 4.0F, 4.0F}},
            {1.0F, 0.0F, 10'000});
        if (!built) return EXIT_FAILURE;
        auto chunk = std::make_shared<NavigationDataChunk>();
        if (!chunk->addNavigationData(built.volume) ||
            !archive.addChunk({index + 1, 4'096, std::move(chunk)}))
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
                         {{x, 0.0F, 0.0F}, {x + 1.0F, 1.0F, 1.0F}}, {}});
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
        routeChecksum += route.chunks.size();
    }
    const double routesMs = std::chrono::duration<double, std::milli>(
        Clock::now() - routesStarted).count();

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
              << "archive_bytes=" << bytes.size() << '\n'
              << "archive_serialize_ms=" << serializeMs << '\n'
              << "archive_deserialize_ms=" << deserializeMs << '\n'
              << "graph_nodes=" << graphNodeCount << '\n'
              << "graph_build_ms=" << graphBuildMs << '\n'
              << "graph_routes=" << routeCount << '\n'
              << "graph_routes_ms=" << routesMs << '\n'
              << "graph_checksum=" << routeChecksum << '\n'
              << "modifiers=" << modifierSnapshot->volumes().size() << '\n'
              << "modifier_snapshot_ms=" << modifierSnapshotMs << '\n'
              << "modifier_lookups=" << lookupCount << '\n'
              << "modifier_lookups_ms=" << modifierLookupsMs << '\n'
              << "modifier_checksum=" << costChecksum << '\n';
    return costChecksum > 0.0F && routeChecksum > 0
               ? EXIT_SUCCESS
               : EXIT_FAILURE;
}
