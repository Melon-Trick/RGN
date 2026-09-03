package fr.vriege.beyondthestar.platform.minecraft.navigation.diagnostics;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngine;
import fr.vriege.beyondthestar.navigation.engine.NavigationRegion;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugSnapshot;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationInfo;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingUpdate;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshDebugSnapshot;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshLink;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshPolygon;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshQueryState;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshTile;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationPathExtractionFailure;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationStreamingSnapshot;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;
import java.util.Optional;

/** Converts SDK-owned debug data into immutable platform contracts. */
public final class GroundDebugSnapshotMapper {
    private GroundDebugSnapshotMapper() {}

    public static NavigationMeshDebugSnapshot capture(
            NavigationEngine navigation,
            NavigationRegion region,
            GroundNavigationInfo info,
            GroundNavigationConfig config,
            GroundStreamingUpdate streaming) {
        try {
            GroundDebugSnapshot snapshot = navigation.captureGroundDebug(region);
            return new NavigationMeshDebugSnapshot(
                    NavigationMeshQueryState.valueOf(snapshot.queryState().name()),
                    NavigationPathExtractionFailure.valueOf(
                            snapshot.extractionFailure().name()),
                    world(snapshot.queryStart()),
                    world(snapshot.queryGoal()),
                    snapshot.projectedStart().map(GroundDebugSnapshotMapper::world),
                    snapshot.projectedGoal().map(GroundDebugSnapshotMapper::world),
                    snapshot.corridorPolygonCount(),
                    info.generatedLinkCount(),
                    totalLinkCapacity(config.maximumGeneratedLinks(), streaming.activeTileCount()),
                    Optional.of(streaming(streaming)),
                    snapshot.tiles().stream()
                            .map(tile -> new NavigationMeshTile(
                                    world(tile.bounds().min()),
                                    world(tile.bounds().max()),
                                    tile.gridX(),
                                    tile.gridY(),
                                    tile.layer(),
                                    tile.firstPolygon(),
                                    tile.polygonCount()))
                            .toList(),
                    snapshot.polygons().stream()
                            .map(polygon -> new NavigationMeshPolygon(
                                    polygon.vertices().stream()
                                            .map(GroundDebugSnapshotMapper::world)
                                            .toList(),
                                    polygon.reference(),
                                    polygon.area(),
                                    polygon.explored(),
                                    polygon.corridor(),
                                    polygon.start(),
                                    polygon.goal(),
                                    polygon.frontier()))
                            .toList(),
                    snapshot.links().stream()
                            .map(link -> new NavigationMeshLink(
                                    world(link.start()),
                                    world(link.end()),
                                    link.radius(),
                                    link.identifier(),
                                    link.bidirectional(),
                                    link.corridor(),
                                    link.attachmentKnown(),
                                    link.startAttached(),
                                    link.endAttached()))
                            .toList());
        } catch (RuntimeException failure) {
            return null;
        }
    }

    private static NavigationStreamingSnapshot streaming(GroundStreamingUpdate update) {
        Objects.requireNonNull(update, "update");
        return new NavigationStreamingSnapshot(
                update.revision(),
                update.inputTriangleCount(),
                update.activeTileCount(),
                update.unchangedTileCount(),
                update.rebuiltTileCount(),
                update.removedTileCount(),
                update.pendingRefinementCount(),
                update.partitionNanoseconds(),
                update.coarseBuildNanoseconds(),
                update.publicationNanoseconds(),
                update.totalNanoseconds());
    }

    private static long totalLinkCapacity(long perTileCapacity, long tileCount) {
        if (perTileCapacity == 0L || tileCount == 0L) {
            return 0L;
        }
        if (perTileCapacity > Long.MAX_VALUE / tileCount) {
            return Long.MAX_VALUE;
        }
        return perTileCapacity * tileCount;
    }

    private static WorldVector world(Vec3 value) {
        return new WorldVector(value.x(), value.z(), value.y());
    }
}
