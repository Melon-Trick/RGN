#include <rgn/navigation/navigation.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {
bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

bool packedOccupancyAndRegions() {
    using namespace rgn;
    // Test every byte mask and every possible child input, including invalid indices.
    for (unsigned mask = 0; mask < 256; ++mask) {
        NavigationNode node;
        node.occupiedChildrenMask = static_cast<std::uint8_t>(mask);
        for (unsigned child = 0; child < 256; ++child) {
            const bool expected = child < 8 && (mask / (1U << child)) % 2U != 0;
            if (!require(node.childOccupied(static_cast<std::uint8_t>(child)) == expected,
                         "child occupancy must preserve all masks and reject invalid indices"))
                return false;
        }
    }

    // Keep all 65,536 valid region/volume pairs live together to detect key collisions.
    VolumeRegionMatrix matrix;
    for (unsigned region = 0; region <= VolumeRegionMatrix::maximumRegionId; ++region)
        for (unsigned volume = 0; volume <= VolumeRegionMatrix::maximumVolumeId; ++volume)
            if (!matrix.setReferenceMask(static_cast<std::uint8_t>(region),
                                         static_cast<std::uint16_t>(volume),
                                         region * 1024U + volume + 1U))
                return require(false, "every valid region/volume pair must be accepted");
    if (!require(matrix.relationCount() == 65536, "packed region keys must not collide"))
        return false;
    for (unsigned region = 0; region <= VolumeRegionMatrix::maximumRegionId; ++region) {
        const auto local = static_cast<std::uint8_t>(region);
        const auto volumes = matrix.referencedVolumes(local);
        if (!require(volumes.size() == 1024, "every region must decode all referenced volumes"))
            return false;
        for (unsigned volume = 0; volume <= VolumeRegionMatrix::maximumVolumeId; ++volume)
            if (!require(volumes[volume] == volume
                             && matrix.referenceMask(local, static_cast<std::uint16_t>(volume))
                                    == region * 1024U + volume + 1U,
                         "region masks and decoded volume order must round-trip"))
                return false;
        if (!require(matrix.clearRegionReferences(local)
                         && matrix.relationCount() == std::size_t{63U - region} * 1024U,
                     "clearing one region must preserve every other region"))
            return false;
    }
    return true;
}
} // namespace

int main() {
    using namespace rgn;
    bool ok = packedOccupancyAndRegions();
    const NodeAddress address{3, 1234, 27};
    ok &= require(NodeAddress{address.packed()} == address, "packed address must round-trip");
    const NodeAddress boundary{14, NodeAddress::maximumNodeIndex, NodeAddress::maximumSubNodeIndex};
    ok &= require(NodeAddress{boundary.packed()} == boundary,
                  "packed address boundary must round-trip");
    const NavigationLeafNode leaf{std::uint64_t{1} << 17U};
    ok &=
        require(leaf.subNodeOccluded(17) && !leaf.subNodeOccluded(18) && !leaf.completelyOccluded(),
                "portable leaf nodes must preserve their 64-subnode occupancy mask");
    const NavigationNode hierarchyNode{spatialEncode({1, 2, 3}), NodeAddress{0, 12}, {}, 0x05U};
    ok &= require(hierarchyNode.hasChildren() && hierarchyNode.childOccupied(0)
                      && hierarchyNode.childOccupied(2) && !hierarchyNode.childOccupied(1),
                  "portable hierarchy nodes must expose child occupancy without Unreal types");
    VolumeRegionMatrix regionMatrix;
    ok &= require(regionMatrix.setRegionReference(3, 42, 7),
                  "cross-volume region reference must be accepted");
    ok &= require(regionMatrix.hasReference(3, 42, 7)
                      && regionMatrix.referenceMask(3, 42) == (std::uint64_t{1} << 7U),
                  "cross-volume region reference must round-trip through its sparse mask");
    ok &= require(!regionMatrix.setRegionReference(3, 1024, 7),
                  "out-of-range volume IDs must be rejected");
    ok &= require(regionMatrix.setReferenceMask(3, 43, std::uint64_t{1} << 9U),
                  "complete reference masks must be assignable");
    ok &= require(regionMatrix.referencedVolumes(3) == std::vector<std::uint16_t>({42, 43}),
                  "referenced volumes must be deterministic and sorted");
    ok &= require(regionMatrix.clearRegionReferences(3) && regionMatrix.relationCount() == 0,
                  "clearing a local region must remove all sparse references");
    const auto invalidPadding = Volume::empty({{-1.0F, -1.0F, -1.0F}, {1.0F, 1.0F, 1.0F}},
                                              {1.0F, std::numeric_limits<float>::quiet_NaN(), 64});
    ok &= require(invalidPadding.error == BuildError::invalidData,
                  "non-finite obstacle padding must be rejected");
    const auto invalidPropagation =
        Volume::empty({{-1.0F, -1.0F, -1.0F}, {1.0F, 1.0F, 1.0F}},
                      {1.0F, 0.0F, 64, 64, std::numeric_limits<float>::infinity()});
    ok &= require(invalidPropagation.error == BuildError::invalidData,
                  "non-finite propagated distance must be rejected");

    TriangleSoup geometry;
    geometry.add({{0.0F, -3.0F, -3.0F}, {0.0F, 3.0F, -3.0F}, {0.0F, 3.0F, 3.0F}});
    geometry.add({{0.0F, -3.0F, -3.0F}, {0.0F, 3.0F, 3.0F}, {0.0F, -3.0F, 3.0F}});
    const auto built =
        Volume::build({{-4.0F, -4.0F, -4.0F}, {4.0F, 4.0F, 4.0F}}, geometry, {1.0F, 0.0F, 1024});
    ok &= require(static_cast<bool>(built), "SVO build must succeed");
    if (!built)
        return EXIT_FAILURE;
    const auto stats = built.volume->stats();
    ok &= require(stats.dimensions == Int3{8, 8, 8}, "SVO must use a power-of-two cube");
    ok &= require(stats.occupiedVoxelCount > 0 && stats.leafCount > 0,
                  "triangle rasterization must populate sparse leaves");
    ok &= require(!stats.occupiedNodesPerLayer.empty(),
                  "SVO hierarchy must contain occupied ancestors");
    const auto clearanceVolume =
        Volume::empty({{-4.0F, -4.0F, -4.0F}, {4.0F, 4.0F, 4.0F}}, {1.0F, 0.0F, 1024});
    ok &= require(static_cast<bool>(clearanceVolume), "clearance test volume must build");
    if (clearanceVolume) {
        clearanceVolume.volume->setOccupied(Int3{4, 4, 4}, true);
        ok &= require(clearanceVolume.volume->hierarchyLayerCount() == 3,
                      "an 8-voxel edge must produce three sparse hierarchy layers");
        ok &= require(clearanceVolume.volume->occupiedChildrenMask(0, spatialEncode({2, 2, 2}))
                          == 0x01U,
                      "the first hierarchy layer must encode occupied child octants");
        const auto hierarchy = clearanceVolume.volume->hierarchyStats();
        ok &= require(hierarchy.size() == 3 && hierarchy.front().voxelScale == 2
                          && hierarchy.back().voxelScale == 8,
                      "hierarchy statistics must expose deterministic voxel scales");
        for (std::int32_t z = 0; z < 2; ++z)
            for (std::int32_t y = 0; y < 2; ++y)
                for (std::int32_t x = 0; x < 2; ++x)
                    clearanceVolume.volume->setOccupied(Int3{x, y, z}, true);
        ok &= require(clearanceVolume.volume->fullyOccupiedChildrenMask(0, spatialEncode({0, 0, 0}))
                          == 0xFFU,
                      "hierarchy layers must distinguish fully blocked nodes from partial nodes");
        ok &= require(clearanceVolume.volume->traversable({3, 4, 4}, 0.4F),
                      "small clearance must fit beside an occupied voxel");
        ok &= require(!clearanceVolume.volume->traversable({3, 4, 4}, 0.6F),
                      "agent clearance must include obstacle voxel surfaces");
        NavigationDynamicOcclusion firstOccluder(clearanceVolume.volume);
        NavigationDynamicOcclusion secondOccluder(clearanceVolume.volume);
        ok &= require(firstOccluder.update({{2, 2, 2}}) && secondOccluder.update({{2, 2, 2}}),
                      "overlapping dynamic occluders must register atomically");
        ok &= require(clearanceVolume.volume->occupied({2, 2, 2}),
                      "dynamic occlusion must affect volume queries");
        ok &= require(firstOccluder.clear() && clearanceVolume.volume->occupied({2, 2, 2}),
                      "one overlapping occluder must not clear another owner");
        ok &= require(secondOccluder.clear() && !clearanceVolume.volume->occupied({2, 2, 2}),
                      "the last dynamic occluder must release its transient voxel");
    }

    const auto incrementalFieldVolume =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {16.0F, 16.0F, 16.0F}}, {1.0F, 0.0F, 4096});
    ok &= require(static_cast<bool>(incrementalFieldVolume),
                  "incremental clearance-field test volume must build");
    if (incrementalFieldVolume) {
        const Int3 sample{8, 8, 8};
        auto& volume = *incrementalFieldVolume.volume;
        volume.clearClearanceFieldCache();
        const ClearanceFieldStats emptyField = volume.clearanceFieldStats();
        ok &= require(volume.clearance(sample, 4.0F) == 4.0F,
                      "a cold clearance-field sample must preserve exact clearance");
        const ClearanceFieldStats coldField = volume.clearanceFieldStats();
        ok &= require(coldField.missCount == emptyField.missCount + 1
                          && coldField.cachedTileCount == 1 && coldField.cachedSampleCount == 1,
                      "a cold query must populate one sparse field sample");
        ok &= require(volume.clearance(sample, 2.0F) == 2.0F,
                      "a larger cached horizon must answer a smaller query exactly");
        const ClearanceFieldStats warmField = volume.clearanceFieldStats();
        ok &= require(warmField.hitCount == coldField.hitCount + 1,
                      "a repeated clearance query must hit the sparse field cache");
        ok &= require(volume.clearance(sample, std::numeric_limits<float>::max()) == 7.5F,
                      "an extreme finite horizon must remain bounded by the volume");

        ok &= require(volume.setOccupied(Int3{10, 8, 8}, true),
                      "a nearby static obstacle must update the volume");
        const ClearanceFieldStats invalidatedField = volume.clearanceFieldStats();
        ok &= require(invalidatedField.invalidatedTileCount > warmField.invalidatedTileCount
                          && invalidatedField.cachedTileCount == 0,
                      "a nearby edit must invalidate every affected cached tile");
        ok &= require(volume.clearance(sample, 4.0F) == 1.5F,
                      "the recomputed field must measure the new obstacle surface");
        const Vec3 wallGradient = volume.clearanceGradient(sample, 4.0F);
        ok &= require(wallGradient.x < -0.99F && std::abs(wallGradient.y) < 0.01F
                          && std::abs(wallGradient.z) < 0.01F,
                      "the clearance gradient must point away from a nearby wall");
        const ClearanceFieldStats propagatedField = volume.clearanceFieldStats();
        ok &= require(propagatedField.incrementalPropagationEnabled
                          && propagatedField.propagatedVoxelCount == 4096
                          && propagatedField.propagationUpdateCount > 0,
                      "bounded volumes must activate incremental distance propagation");
        ok &= require(volume.setOccupied(Int3{10, 8, 8}, false)
                          && volume.clearance(sample, 4.0F) == 4.0F,
                      "removing a static obstacle must restore local clearance");

        volume.clearClearanceFieldCache();
        ok &= require(volume.clearance({12, 12, 12}, 2.0F) == 2.0F,
                      "a remote sparse field tile must be cacheable");
        const ClearanceFieldStats beforeRemoteEdit = volume.clearanceFieldStats();
        ok &=
            require(volume.setOccupied(Int3{0, 0, 0}, true), "a remote edit must update occupancy");
        const ClearanceFieldStats afterRemoteEdit = volume.clearanceFieldStats();
        ok &= require(afterRemoteEdit.cachedTileCount == beforeRemoteEdit.cachedTileCount
                          && afterRemoteEdit.invalidatedTileCount
                                 == beforeRemoteEdit.invalidatedTileCount,
                      "an edit outside a tile's horizon must preserve that tile");
        static_cast<void>(volume.clearance({12, 12, 12}, 2.0F));
        ok &= require(volume.clearanceFieldStats().hitCount == afterRemoteEdit.hitCount + 1,
                      "a tile preserved by incremental invalidation must remain warm");
        static_cast<void>(volume.setOccupied(Int3{0, 0, 0}, false));

        volume.clearClearanceFieldCache();
        static_cast<void>(volume.clearance({7, 7, 7}, 2.0F));
        NavigationDynamicOcclusion movingObstacle(incrementalFieldVolume.volume);
        ok &= require(movingObstacle.update({{0, 0, 0}}),
                      "a remote moving obstacle must be accepted");
        const ClearanceFieldStats beforeLongMove = volume.clearanceFieldStats();
        ok &= require(movingObstacle.update({{15, 15, 15}}),
                      "a dynamic obstacle must move atomically");
        const ClearanceFieldStats afterLongMove = volume.clearanceFieldStats();
        ok &= require(afterLongMove.invalidatedTileCount == beforeLongMove.invalidatedTileCount,
                      "a long dynamic move must invalidate its endpoints, not the space between");
        static_cast<void>(movingObstacle.clear());

        NavigationDynamicOcclusion dynamicObstacle(incrementalFieldVolume.volume);
        ok &= require(dynamicObstacle.update({{9, 8, 8}}) && volume.clearance(sample, 4.0F) == 0.5F,
                      "dynamic occlusion must invalidate and refresh nearby clearance");
        ok &= require(dynamicObstacle.clear() && volume.clearance(sample, 4.0F) == 4.0F,
                      "clearing dynamic occlusion must refresh the field again");

        ok &= require(volume.setOccupied(Int3{10, 10, 10}, true),
                      "a diagonal obstacle must update the propagated field");
        const float expectedDiagonalClearance = std::sqrt(1.5F * 1.5F * 3.0F);
        ok &=
            require(std::abs(volume.clearance(sample, 4.0F) - expectedDiagonalClearance) < 1.0e-4F,
                    "propagation must retain exact voxel-surface distance diagonally");
        const float expectedPositionClearance =
            std::sqrt(1.25F * 1.25F + 1.5F * 1.5F + 1.5F * 1.5F);
        ok &= require(
            std::abs(volume.clearanceAt({8.75F, 8.5F, 8.5F}, 4.0F) - expectedPositionClearance)
                < 1.0e-4F,
            "position clearance must measure exact obstacle-surface distance off-center");
        static_cast<void>(volume.setOccupied(Int3{10, 10, 10}, false));
    }
    const auto sparseFallbackVolume =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {16.0F, 16.0F, 16.0F}}, {1.0F, 0.0F, 4096, 0});
    ok &= require(
        static_cast<bool>(sparseFallbackVolume)
            && !sparseFallbackVolume.volume->clearanceFieldStats().incrementalPropagationEnabled,
        "the propagated field budget must permit an explicit sparse fallback");
    if (sparseFallbackVolume) {
        static_cast<void>(sparseFallbackVolume.volume->setOccupied(Int3{10, 10, 10}, true));
        const float expected = std::sqrt(1.5F * 1.5F * 3.0F);
        ok &= require(std::abs(sparseFallbackVolume.volume->clearance({8, 8, 8}, 4.0F) - expected)
                          < 1.0e-4F,
                      "the sparse fallback must match propagated surface distance");
    }

    const auto propagatedDifferential =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {16.0F, 16.0F, 16.0F}}, {1.0F, 0.0F, 4096, 4096, 8.0F});
    const auto exactDifferential =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {16.0F, 16.0F, 16.0F}}, {1.0F, 0.0F, 4096, 0});
    ok &= require(static_cast<bool>(propagatedDifferential) && static_cast<bool>(exactDifferential),
                  "differential distance-field volumes must build");
    if (propagatedDifferential && exactDifferential) {
        std::uint32_t sequence = 0xB37A5EEDU;
        const auto nextCoordinate = [&sequence]() {
            const auto next = [&sequence]() {
                sequence = sequence * 1'664'525U + 1'013'904'223U;
                return static_cast<std::int32_t>(2U + sequence % 12U);
            };
            return Int3{next(), next(), next()};
        };
        for (std::size_t update = 0; update < 64; ++update) {
            const Int3 edited = nextCoordinate();
            const bool occupied = !propagatedDifferential.volume->occupied(edited);
            ok &= require(propagatedDifferential.volume->setOccupied(edited, occupied)
                              && exactDifferential.volume->setOccupied(edited, occupied),
                          "differential occupancy edits must remain synchronized");
            for (std::size_t query = 0; query < 8; ++query) {
                const Int3 sampleCoordinate = nextCoordinate();
                const float propagated =
                    propagatedDifferential.volume->clearance(sampleCoordinate, 5.0F);
                const float exact = exactDifferential.volume->clearance(sampleCoordinate, 5.0F);
                ok &= require(std::abs(propagated - exact) < 1.0e-4F,
                              "incremental propagation must match exact clearance after edits");

                const Vec3 samplePosition{static_cast<float>(sampleCoordinate.x) + 0.2F,
                                          static_cast<float>(sampleCoordinate.y) + 0.6F,
                                          static_cast<float>(sampleCoordinate.z) + 0.8F};
                const float propagatedAt =
                    propagatedDifferential.volume->clearanceAt(samplePosition, 5.0F);
                const float exactAt = exactDifferential.volume->clearanceAt(samplePosition, 5.0F);
                ok &=
                    require(std::abs(propagatedAt - exactAt) < 1.0e-4F,
                            "bounded point clearance must match exhaustive clearance after edits");
            }
        }
    }
    ok &= require(PartitionedVolumeBuildSettings{}.valid(),
                  "default partitioned volume settings must be valid");
    ok &= require(parentSpatialCode(spatialEncode({2, 4, 6})) == spatialEncode({1, 2, 3}),
                  "spatial parent traversal must preserve octree coordinates");
    const auto rayBox = rayBoxIntersection(
        {{-1.0F, -1.0F, -1.0F}, {1.0F, 1.0F, 1.0F}}, {-2.0F, 0.0F, 0.0F}, {1.0F, 0.0F, 0.0F}, 4.0F);
    ok &=
        require(rayBox.has_value() && rayBox->entryDistance == 1.0F && rayBox->exitDistance == 3.0F,
                "portable ray-box utility must return bounded entry and exit distances");
    ok &= require(Raycaster::trace(*built.volume, {-3.5F, 0.0F, 0.0F}, {3.5F, 0.0F, 0.0F}).blocked,
                  "ray must hit rasterized wall");
    ok &= require(Raycaster::trace(*built.volume,
                                   {std::numeric_limits<float>::quiet_NaN(), 0.0F, 0.0F},
                                   {3.5F, 0.0F, 0.0F})
                      .blocked,
                  "invalid ray inputs must fail closed");
    const auto coordinate = built.volume->worldToVoxel({-3.5F, -3.5F, -3.5F});
    ok &= require(coordinate.has_value(), "world-to-voxel conversion must succeed");
    if (coordinate) {
        const auto revision = built.volume->revision();
        ok &= require(built.volume->setOccupied(*coordinate, true),
                      "dynamic occupation must report a change");
        ok &= require(built.volume->revision() == revision + 1,
                      "dynamic update must advance revision");
        const Int3 leafCoordinate{coordinate->x / 4, coordinate->y / 4, coordinate->z / 4};
        ok &= require(built.volume->leafMask(leafCoordinate) != 0,
                      "leaf mask must reflect dynamic occupation");
    }
    const ConeCastResult cone =
        castCone(*built.volume, {{-3.5F, 0.0F, 0.0F}, {1.0F, 0.0F, 0.0F}, 7.0F, 0.5F});
    ok &= require(!cone.occupiedVoxels.empty(), "cone cast must report occupied voxels");
    const ConeCastResult invalidCone = castCone(
        *built.volume,
        {{-3.5F, 0.0F, 0.0F}, {1.0F, 0.0F, 0.0F}, std::numeric_limits<float>::infinity(), 0.5F});
    ok &= require(invalidCone.occupiedVoxels.empty(), "non-finite cones must be rejected");
    const std::vector<std::shared_ptr<Volume>> rayVolumes{built.volume};
    const auto multiRay = NavigationMultiChunkRaycaster::trace(
        rayVolumes, {-3.5F, 0.0F, 0.0F}, {3.5F, 0.0F, 0.0F}, 0.0F, true);
    ok &= require(multiRay.blocked && multiRay.volume == built.volume->id()
                      && !multiRay.multiChunkTraversal.empty(),
                  "multi-chunk raycasting must preserve hit ownership and traversal");
    const auto multiCone = NavigationMultiChunkConeCaster::cast(
        rayVolumes, {{-3.5F, 0.0F, 0.0F}, {1.0F, 0.0F, 0.0F}, 7.0F, 0.5F});
    ok &= require(!multiCone.occupiedVoxels.empty()
                      && multiCone.occupiedVoxels.front().volume == built.volume->id(),
                  "multi-chunk cone casting must preserve occupied-volume identity");
    std::stringstream storage(std::ios::in | std::ios::out | std::ios::binary);
    ok &= require(built.volume->serialize(storage), "bounded SVO serialization must succeed");
    const std::string encodedVolume = storage.str();
    ok &= require(encodedVolume.size() >= 8 && encodedVolume.substr(0, 8) == "RGNVOL01",
                  "new volume archives must use the RGN magic");
    ok &= require(encodedVolume.size() >= 12 && static_cast<unsigned char>(encodedVolume[8]) == 2U
                      && encodedVolume[9] == 0 && encodedVolume[10] == 0 && encodedVolume[11] == 0,
                  "shared binary primitives must encode integers little-endian");
    storage.seekg(0);
    const auto restored = Volume::deserialize(storage, {1024, 1024});
    ok &= require(static_cast<bool>(restored), "bounded SVO deserialization must succeed");
    if (restored) {
        ok &= require(restored.volume->stats().occupiedVoxelCount
                          == built.volume->stats().occupiedVoxelCount,
                      "SVO serialization must preserve occupancy");
        ok &= require(restored.volume->id() == built.volume->id(),
                      "SVO serialization must preserve stable volume identity");
        VolumeRegistry ids;
        ok &= require(ids.registerVolume(built.volume) && !ids.registerVolume(restored.volume)
                          && ids.volume(built.volume->id()) == built.volume,
                      "volume registry must reject a distinct object with a colliding stable ID");
    }
    storage.clear();
    storage.seekg(0);
    const auto rejected = Volume::deserialize(storage, {1024, 1});
    ok &= require(rejected.error == BuildError::invalidData,
                  "deserialization must enforce allocation limits");
    std::string legacyVolume = encodedVolume;
    legacyVolume.replace(0, 8, "BTSVOL01");
    std::istringstream previousVolumeStorage(legacyVolume, std::ios::in | std::ios::binary);
    const auto previousVolume = Volume::deserialize(previousVolumeStorage, {1024, 1024});
    ok &= require(previousVolume && previousVolume.volume->id() == built.volume->id()
                      && previousVolume.volume->stats().occupiedVoxelCount
                             == built.volume->stats().occupiedVoxelCount,
                  "pre-rename volume archives must preserve identity and occupancy");
    legacyVolume.replace(0, 8, "NAV3DSVO");
    std::istringstream legacyStorage(legacyVolume, std::ios::in | std::ios::binary);
    ok &= require(static_cast<bool>(Volume::deserialize(legacyStorage, {1024, 1024})),
                  "legacy volume archives must remain readable");

    NavigationChunk chunk;
    ok &= require(chunk.addVolume(built.volume), "chunk must accept its volume");
    const SpatialCode edgeCode = spatialEncode({0, 0, 0});
    ChunkBoundaryVoxel edge;
    edge.spatialCode = edgeCode;
    edge.volumeIndex = 0;
    edge.layer = 0;
    edge.navigable = true;
    edge.boundaryFaces = boundaryFaceBit(BoundaryFace::minimumX);
    edge.adjacentChunkVoxels = {{built.volume->id(), spatialEncode({1, 0, 0})}};
    ok &=
        require(chunk.setBoundaryVoxels({edge}), "data chunk must index validated boundary voxels");
    ok &= require(chunk.boundaryVoxel(edgeCode) != nullptr
                      && chunk.boundaryVoxel(edgeCode)->on(BoundaryFace::minimumX),
                  "boundary lookup must preserve face metadata");
    std::stringstream chunkStorage(std::ios::in | std::ios::out | std::ios::binary);
    ok &= require(chunk.serialize(chunkStorage), "data chunk serialization must succeed");
    const std::string encodedChunk = chunkStorage.str();
    ok &= require(encodedChunk.size() >= 8 && encodedChunk.substr(0, 8) == "RGNCHK01",
                  "new chunk archives must use the RGN magic");
    chunkStorage.seekg(0);
    const auto restoredChunk =
        NavigationChunk::deserialize(chunkStorage, {4, 16, 32, {1024, 1024}});
    ok &= require(restoredChunk.has_value() && restoredChunk->volumes().size() == 1
                      && restoredChunk->boundaryVoxel(edgeCode) != nullptr,
                  "bounded data chunk deserialization must restore volume and edge data");
    std::string legacyChunk = encodedChunk;
    legacyChunk.replace(0, 8, "BTSCHK01");
    std::istringstream previousChunkStorage(legacyChunk, std::ios::in | std::ios::binary);
    const auto previousChunk =
        NavigationChunk::deserialize(previousChunkStorage, {4, 16, 32, {1024, 1024}});
    ok &= require(previousChunk && previousChunk->volumes().size() == 1
                      && previousChunk->boundaryVoxel(edgeCode) != nullptr,
                  "pre-rename chunk archives must preserve volume and edge data");
    legacyChunk.replace(0, 8, "N3DCHNK1");
    std::istringstream legacyChunkStorage(legacyChunk, std::ios::in | std::ios::binary);
    ok &= require(
        NavigationChunk::deserialize(legacyChunkStorage, {4, 16, 32, {1024, 1024}}).has_value(),
        "legacy chunk archives must remain readable");

    const auto leftVolume =
        Volume::empty({{-2.0F, 0.0F, 0.0F}, {0.0F, 2.0F, 2.0F}}, {1.0F, 0.0F, 64});
    const auto middleVolume =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {2.0F, 2.0F, 2.0F}}, {0.5F, 0.0F, 64});
    const auto farRightVolume =
        Volume::empty({{2.0F, 0.0F, 0.0F}, {4.0F, 2.0F, 2.0F}}, {1.0F, 0.0F, 64});
    const auto separatedVolume =
        Volume::empty({{4.01F, 0.0F, 0.0F}, {6.01F, 2.0F, 2.0F}}, {1.0F, 0.0F, 64});
    ok &= require(leftVolume && middleVolume && farRightVolume && separatedVolume,
                  "mixed-resolution chunk-builder test volumes must build");
    if (leftVolume && middleVolume && farRightVolume && separatedVolume) {
        auto left = std::make_shared<NavigationChunk>();
        auto middle = std::make_shared<NavigationChunk>();
        auto right = std::make_shared<NavigationChunk>();
        auto separated = std::make_shared<NavigationChunk>();
        ok &= require(left->addVolume(leftVolume.volume) && middle->addVolume(middleVolume.volume)
                          && right->addVolume(farRightVolume.volume)
                          && separated->addVolume(separatedVolume.volume),
                      "batch topology fixtures must accept their volumes");
        const std::vector<std::shared_ptr<NavigationChunk>> sources{left, middle, right, separated};
        NavigationChunkBuildSettings parallelSettings;
        parallelSettings.workerCount = 4;
        const NavigationChunkBuildResult prepared =
            NavigationChunkBuilder::prepare(sources, parallelSettings);
        NavigationChunkBuildSettings singleWorkerSettings;
        singleWorkerSettings.workerCount = 1;
        const NavigationChunkBuildResult singleWorkerPrepared =
            NavigationChunkBuilder::prepare(sources, singleWorkerSettings);
        ok &= require(static_cast<bool>(prepared) && static_cast<bool>(singleWorkerPrepared)
                          && prepared.stats.chunks == 4 && prepared.stats.volumes == 4
                          && prepared.stats.connections > 0 && prepared.stats.workersUsed == 4
                          && singleWorkerPrepared.stats.workersUsed == 1,
                      "batch preparation must extract and connect chunk boundaries");
        ok &= require(prepared && prepared.stats.spatialBuckets > 0
                          && prepared.stats.candidatePairsTested
                                 < prepared.stats.boundaryVoxels * prepared.stats.boundaryVoxels,
                      "spatial baking must prune the quadratic boundary-pair search");
        const auto serializePrepared = [](const NavigationChunkBuildResult& build) {
            std::ostringstream encoded(std::ios::binary | std::ios::out);
            for (const auto& preparedChunk : build.chunks)
                if (!preparedChunk || !preparedChunk->serialize(encoded))
                    return std::string{};
            return encoded.str();
        };
        ok &= require(prepared.stats.connections == singleWorkerPrepared.stats.connections
                          && prepared.stats.spatialBuckets
                                 == singleWorkerPrepared.stats.spatialBuckets
                          && prepared.stats.candidatePairsTested
                                 == singleWorkerPrepared.stats.candidatePairsTested
                          && serializePrepared(prepared) == serializePrepared(singleWorkerPrepared),
                      "parallel topology baking must be byte-for-byte deterministic");
        bool middleToLeft{};
        bool middleToRight{};
        bool crossedRejectedGap{};
        if (prepared) {
            for (const auto& preparedChunk : prepared.chunks)
                for (const auto& boundaryVoxel : preparedChunk->boundaryVoxels())
                    for (const auto& adjacent : boundaryVoxel.adjacentChunkVoxels) {
                        if (preparedChunk == prepared.chunks[1]) {
                            middleToLeft |= adjacent.volume == leftVolume.volume->id();
                            middleToRight |= adjacent.volume == farRightVolume.volume->id();
                        }
                        crossedRejectedGap |= adjacent.volume == separatedVolume.volume->id()
                                              || (preparedChunk == prepared.chunks[3]
                                                  && !boundaryVoxel.adjacentChunkVoxels.empty());
                    }
        }
        ok &= require(middleToLeft && middleToRight,
                      "one generated chunk must retain portals to every neighbour");
        ok &= require(!crossedRejectedGap, "spatial baking must preserve the configured world gap");
        ok &= require(left->boundaryVoxels().empty() && middle->boundaryVoxels().empty()
                          && right->boundaryVoxels().empty() && separated->boundaryVoxels().empty(),
                      "chunk preparation must never mutate source chunks");
        NavigationChunkBuildSettings rejectedSettings;
        rejectedSettings.maximumBoundaryVoxelsPerChunk = 1;
        const NavigationChunkBuildResult rejectedChunkBuild =
            NavigationChunkBuilder::prepare(sources, rejectedSettings);
        ok &= require(!rejectedChunkBuild && left->boundaryVoxels().empty(),
                      "failed topology preparation must be transactional");
        NavigationChunkBuildSettings excessiveWorkerSettings;
        excessiveWorkerSettings.workerCount = NavigationChunkBuildSettings::maximumWorkerCount + 1;
        const NavigationChunkBuildResult excessiveWorkers =
            NavigationChunkBuilder::prepare(sources, excessiveWorkerSettings);
        ok &= require(!excessiveWorkers && left->boundaryVoxels().empty(),
                      "topology worker limits must be validated transactionally");
    }

    PartitionedVolumeBuildSettings partitionSettings;
    partitionSettings.volume = {1.0F, 0.0F, 64};
    partitionSettings.maximumVolumePartitionSize = 2.0F;
    partitionSettings.maximumSubVolumesPerAxis = 4;
    TriangleSoup emptyGeometry;
    const VolumeBuildRegion boundsDescriptor(
        {{0.0F, 0.0F, 0.0F}, {5.0F, 2.0F, 2.0F}}, partitionSettings, "partition-test");
    const auto partitions = boundsDescriptor.build(emptyGeometry);
    ok &= require(static_cast<bool>(partitions) && partitions.partitions.size() == 3,
                  "automatic volume partitioning must split oversized bounds deterministically");
    if (partitions) {
        ok &= require(
            partitions.partitions.front().volume->worldToVoxel({0.5F, 0.5F, 0.5F}).has_value()
                && partitions.partitions.back()
                       .volume->worldToVoxel({4.5F, 0.5F, 0.5F})
                       .has_value(),
            "partitioned volume data must preserve endpoint coverage");
        std::vector<std::shared_ptr<Volume>> partitionVolumes;
        partitionVolumes.reserve(partitions.partitions.size());
        for (const auto& partition : partitions.partitions)
            partitionVolumes.push_back(partition.volume);
        VolumeRegistry partitionRegistry;
        ok &= require(partitionRegistry.registerVolumes(partitionVolumes)
                          && partitionRegistry.volumeIds().size() == partitionVolumes.size(),
                      "generated partitions must own unique stable volume IDs");
        const auto partitionChunk = NavigationChunkBuilder::fromPartitions(partitions);
        const std::array<std::shared_ptr<NavigationChunk>, 1> partitionSources{partitionChunk};
        const NavigationChunkBuildResult preparedPartitions =
            NavigationChunkBuilder::prepare(partitionSources);
        ok &= require(partitionChunk && preparedPartitions && preparedPartitions.stats.volumes == 3
                          && preparedPartitions.stats.connections > 0
                          && preparedPartitions.stats.workersUsed == 1,
                      "partition output must become streaming-ready without manual portals");
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
