package fr.vriege.beyondthestar.navigation.ground;

import fr.vriege.beyondthestar.geometry.Bounds3;

/**
 * Observable rasterization and polygonization summary for a built ground mesh.
 *
 * @param bounds world-space bounds represented by the mesh
 * @param width horizontal raster width in cells
 * @param depth horizontal raster depth in cells
 * @param triangleCount number of input triangles consumed by the build
 * @param walkableTriangleCount number of input triangles classified as walkable
 * @param spanCount number of compact heightfield spans produced by rasterization
 * @param polygonCount number of navigation polygons available for queries
 * @param generatedLinkCount number of automatic point-to-point traversal links in the mesh
 * @param timings native build-stage durations
 */
public record GroundNavigationInfo(
        Bounds3 bounds,
        int width,
        int depth,
        long triangleCount,
        long walkableTriangleCount,
        long spanCount,
        long polygonCount,
        long generatedLinkCount,
        GroundBuildTimings timings) {}
