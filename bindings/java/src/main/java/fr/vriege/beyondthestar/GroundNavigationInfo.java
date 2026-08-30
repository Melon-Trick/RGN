package fr.vriege.beyondthestar;

/** Observable rasterization and polygonization summary for a built ground mesh. */
public record GroundNavigationInfo(
    Bounds3 bounds,
    int width,
    int depth,
    long triangleCount,
    long walkableTriangleCount,
    long spanCount,
    long polygonCount
) {}
