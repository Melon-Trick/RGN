package fr.vriege.beyondthestar.navigation.ground;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.List;
import java.util.Objects;
import java.util.Optional;

/**
 * Immutable, bounded rendering snapshot of a ground mesh and its last Detour query.
 *
 * @param queryState last completed query stage
 * @param extractionFailure exact path-extraction failure, or {@code NONE}
 * @param queryStart originally requested start
 * @param queryGoal originally requested goal
 * @param projectedStart start projected onto the ground mesh, when available
 * @param projectedGoal goal projected onto the ground mesh, when available
 * @param corridorPolygonCount number of polygons in the extracted corridor
 * @param tiles spatial mesh partitions
 * @param polygons convex mesh polygons annotated with query state
 * @param links off-mesh traversal connections
 */
public record GroundDebugSnapshot(
        GroundDebugQueryState queryState,
        GroundPathExtractionFailure extractionFailure,
        Vec3 queryStart,
        Vec3 queryGoal,
        Optional<Vec3> projectedStart,
        Optional<Vec3> projectedGoal,
        long corridorPolygonCount,
        List<GroundDebugTile> tiles,
        List<GroundDebugPolygon> polygons,
        List<GroundDebugLink> links) {
    /** Defensively copies every collection and validates optional values. */
    public GroundDebugSnapshot {
        Objects.requireNonNull(queryState, "queryState");
        Objects.requireNonNull(extractionFailure, "extractionFailure");
        Objects.requireNonNull(queryStart, "queryStart");
        Objects.requireNonNull(queryGoal, "queryGoal");
        Objects.requireNonNull(projectedStart, "projectedStart");
        Objects.requireNonNull(projectedGoal, "projectedGoal");
        tiles = List.copyOf(Objects.requireNonNull(tiles, "tiles"));
        polygons = List.copyOf(Objects.requireNonNull(polygons, "polygons"));
        links = List.copyOf(Objects.requireNonNull(links, "links"));
    }
}
