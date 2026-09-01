package fr.vriege.beyondthestar.platform.minecraft.contract;

import java.util.Objects;

/** One native navmesh tile and its flattened polygon range. */
public record NavigationMeshTile(
        WorldVector minimum,
        WorldVector maximum,
        int gridX,
        int gridY,
        int layer,
        long firstPolygon,
        long polygonCount) {
    public NavigationMeshTile {
        Objects.requireNonNull(minimum, "minimum");
        Objects.requireNonNull(maximum, "maximum");
    }
}
