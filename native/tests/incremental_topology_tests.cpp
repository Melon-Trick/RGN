#include <beyond_the_stars/navigation/navigation.h>

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

bool require(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}

std::shared_ptr<beyond_the_stars::NavigationChunk> makeChunk(
    beyond_the_stars::Aabb bounds, float voxelSize = 1.0F) {
    const auto built = beyond_the_stars::Volume::empty(
        bounds, {voxelSize, 0.0F, 100'000});
    if (!built) return {};
    auto chunk = std::make_shared<beyond_the_stars::NavigationChunk>();
    if (!chunk->addVolume(built.volume)) return {};
    return chunk;
}

std::string serializeChunk(
    const std::shared_ptr<beyond_the_stars::NavigationChunk>& chunk) {
    std::ostringstream output(std::ios::binary | std::ios::out);
    return chunk && chunk->serialize(output) ? output.str() : std::string{};
}

bool matchesCompleteRebuild(
    const beyond_the_stars::NavigationWorldArchive& archive) {
    using namespace beyond_the_stars;
    std::vector<std::shared_ptr<NavigationChunk>> sources;
    for (const auto& record : archive.chunks())
        sources.push_back(record.data);
    const NavigationChunkBuildResult complete =
        NavigationChunkBuilder::prepare(sources);
    if (!complete || complete.chunks.size() != archive.chunks().size())
        return false;
    for (std::size_t index = 0; index < complete.chunks.size(); ++index)
        if (serializeChunk(archive.chunks()[index].data) !=
            serializeChunk(complete.chunks[index]))
            return false;
    return true;
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = true;

    NavigationWorldArchive archive;
    std::vector<NavigationWorldChunkRecord> records;
    for (std::size_t index = 0; index < 5; ++index) {
        const float x = static_cast<float>(index * 4);
        const auto data = makeChunk(
            {{x, 0.0F, 0.0F}, {x + 4.0F, 4.0F, 4.0F}});
        if (!data) return EXIT_FAILURE;
        records.push_back({index + 1, 512, data});
    }
    const auto initial = archive.addGeneratedChunks(records);
    ok &= require(initial && initial->chunksRebuilt == 5 &&
                      initial->chunksReused == 0,
                  "initial baking must report every prepared chunk");
    std::vector<std::shared_ptr<NavigationChunk>> previousGeneration;
    for (const auto& record : archive.chunks())
        previousGeneration.push_back(record.data);
    const VolumeId replacedVolume =
        previousGeneration[2]->primaryVolume()->id();
    const auto replacement = makeChunk(
        {{8.0F, 0.0F, 0.0F}, {12.0F, 4.0F, 4.0F}});
    if (!replacement) return EXIT_FAILURE;
    const VolumeId replacementVolume = replacement->primaryVolume()->id();
    const auto update = archive.rebuildGeneratedChunks(
        {{3, 768, replacement}});
    ok &= require(update && update->chunks == 5 &&
                      update->chunksEvaluated == 5 &&
                      update->chunksRebuilt == 3 &&
                      update->chunksReused == 2 &&
                      archive.chunks()[0].data == previousGeneration[0] &&
                      archive.chunks()[4].data == previousGeneration[4] &&
                      archive.chunks()[1].data != previousGeneration[1] &&
                      archive.chunks()[2].estimatedBytes == 768,
                  "only the dirty chunk and its neighbours may be replaced");
    bool staleLink{};
    bool linkedToReplacement{};
    for (const auto& record : archive.chunks())
        for (const auto& boundary : record.data->boundaryVoxels())
            for (const auto& adjacent : boundary.adjacentChunkVoxels) {
                staleLink |= adjacent.volume == replacedVolume;
                linkedToReplacement |= adjacent.volume == replacementVolume;
            }
    ok &= require(!staleLink && linkedToReplacement &&
                      matchesCompleteRebuild(archive),
                  "incremental output must match a complete rebuild");

    const auto unchangedEndpoint = archive.chunks()[0].data;
    const auto movedReplacement = makeChunk(
        {{20.0F, 0.0F, 0.0F}, {24.0F, 4.0F, 4.0F}});
    if (!movedReplacement) return EXIT_FAILURE;
    const VolumeId movedVolume = movedReplacement->primaryVolume()->id();
    const auto moved = archive.rebuildGeneratedChunks(
        {{3, 896, movedReplacement}});
    bool staleMovedLink{};
    bool linkedToMovedVolume{};
    for (const auto& record : archive.chunks())
        for (const auto& boundary : record.data->boundaryVoxels())
            for (const auto& adjacent : boundary.adjacentChunkVoxels) {
                staleMovedLink |= adjacent.volume == replacementVolume;
                linkedToMovedVolume |= adjacent.volume == movedVolume;
            }
    ok &= require(moved && moved->chunksEvaluated == 5 &&
                      moved->chunksRebuilt == 4 && moved->chunksReused == 1 &&
                      archive.chunks()[0].data == unchangedEndpoint &&
                      !staleMovedLink && linkedToMovedVolume &&
                      matchesCompleteRebuild(archive),
                  "moving a chunk must update its old and new neighbourhoods");

    NavigationWorldArchive denseArchive;
    std::vector<NavigationWorldChunkRecord> denseRecords;
    denseRecords.push_back(
        {1, 512, makeChunk(
            {{-2.0F, 0.0F, 0.0F}, {0.0F, 2.0F, 2.0F}}, 2.0F)});
    denseRecords.push_back(
        {2, 512, makeChunk(
            {{0.0F, 0.0F, 0.0F}, {2.0F, 2.0F, 2.0F}}, 2.0F)});
    for (NavigationChunkId id = 3; id <= 6; ++id)
        denseRecords.push_back(
            {id, 512, makeChunk(
                {{2.0F, 0.0F, 0.0F}, {4.0F, 2.0F, 2.0F}}, 2.0F)});
    if (std::any_of(
            denseRecords.begin(), denseRecords.end(),
            [](const auto& record) { return !record.data; }) ||
        !denseArchive.addGeneratedChunks(denseRecords))
        return EXIT_FAILURE;
    const VolumeId oldDenseDirty =
        denseArchive.chunks()[0].data->primaryVolume()->id();
    const auto contextOnly = denseArchive.chunks()[2].data;
    const auto movedDenseDirty = makeChunk(
        {{-10.0F, 0.0F, 0.0F}, {-8.0F, 2.0F, 2.0F}}, 2.0F);
    if (!movedDenseDirty) return EXIT_FAILURE;
    const auto denseUpdate = denseArchive.rebuildGeneratedChunks(
        {{1, 512, movedDenseDirty}});
    bool denseStaleLink{};
    std::size_t sourceNeighbours{};
    for (const auto& boundary :
         denseArchive.chunks()[1].data->boundaryVoxels()) {
        sourceNeighbours = std::max(
            sourceNeighbours, boundary.adjacentChunkVoxels.size());
        for (const auto& adjacent : boundary.adjacentChunkVoxels)
            denseStaleLink |= adjacent.volume == oldDenseDirty;
    }
    ok &= require(denseUpdate && denseUpdate->chunksEvaluated == 6 &&
                      denseUpdate->chunksRebuilt == 2 &&
                      denseUpdate->chunksReused == 4 &&
                      denseArchive.chunks()[2].data == contextOnly &&
                      sourceNeighbours == 3 && !denseStaleLink &&
                      matchesCompleteRebuild(denseArchive),
                  "context must recover candidates hidden by top-N truncation");

    const auto committedMiddle = archive.chunks()[2].data;
    ok &= require(!archive.rebuildGeneratedChunks(
                      {{99, 512, replacement}}) &&
                      archive.chunks()[2].data == committedMiddle,
                  "a failed update must preserve the committed generation");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
