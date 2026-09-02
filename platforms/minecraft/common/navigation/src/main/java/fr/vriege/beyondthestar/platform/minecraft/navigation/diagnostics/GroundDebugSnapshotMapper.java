package fr.vriege.beyondthestar.platform.minecraft.navigation.diagnostics;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngine;
import fr.vriege.beyondthestar.navigation.engine.NavigationRegion;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugSnapshot;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationInfo;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshDebugSnapshot;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshLink;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshPolygon;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshQueryState;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshTile;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationPathExtractionFailure;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;

/** Converts SDK-owned debug data into immutable platform contracts. */
public final class GroundDebugSnapshotMapper {
    private GroundDebugSnapshotMapper() {}

    public static NavigationMeshDebugSnapshot capture(
            NavigationEngine navigation,
            NavigationRegion region,
            GroundNavigationInfo info,
            GroundNavigationConfig config) {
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
                    config.maximumGeneratedLinks(),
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

    private static WorldVector world(Vec3 value) {
        return new WorldVector(value.x(), value.z(), value.y());
    }
}
