package fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.List;
import java.util.Objects;

/** One convex native navmesh polygon with last-query annotations. */
public record NavigationMeshPolygon(
        List<WorldVector> vertices,
        long reference,
        int area,
        boolean explored,
        boolean corridor,
        boolean start,
        boolean goal,
        boolean frontier) {
    public NavigationMeshPolygon {
        vertices = List.copyOf(Objects.requireNonNull(vertices, "vertices"));
        if (vertices.size() < 3) {
            throw new IllegalArgumentException("navigation mesh polygon requires at least three vertices");
        }
    }
}
