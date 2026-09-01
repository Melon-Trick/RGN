package fr.vriege.beyondthestar.platform.minecraft.contract;

import java.util.List;
import java.util.Objects;
import java.util.Optional;

/** Immutable engine-neutral rendering view of the native ground mesh and last Detour query. */
public record NavigationMeshDebugSnapshot(
        NavigationMeshQueryState queryState,
        WorldVector queryStart,
        WorldVector queryGoal,
        Optional<WorldVector> projectedStart,
        Optional<WorldVector> projectedGoal,
        long corridorPolygonCount,
        List<NavigationMeshTile> tiles,
        List<NavigationMeshPolygon> polygons,
        List<NavigationMeshLink> links) {
    public NavigationMeshDebugSnapshot {
        Objects.requireNonNull(queryState, "queryState");
        Objects.requireNonNull(queryStart, "queryStart");
        Objects.requireNonNull(queryGoal, "queryGoal");
        Objects.requireNonNull(projectedStart, "projectedStart");
        Objects.requireNonNull(projectedGoal, "projectedGoal");
        tiles = List.copyOf(Objects.requireNonNull(tiles, "tiles"));
        polygons = List.copyOf(Objects.requireNonNull(polygons, "polygons"));
        links = List.copyOf(Objects.requireNonNull(links, "links"));
    }
}
