package fr.vriege.beyondthestar.navigation.query.corridor;

/**
 * One cell in query order; all indices address the complete snapshot, including in paged reads.
 * @param reference cell identity scoped to the snapshot source
 * @param firstVertex first vertex in the snapshot
 * @param boundaryVertexCount boundary vertices preceding additional detail vertices
 * @param vertexCount total vertices belonging to this cell
 * @param firstTriangle first detail triangle in the snapshot
 * @param triangleCount number of detail triangles
 * @param transition true for a discontinuity, never an ordinary walkable surface
 */
public record NavigationCorridorCell(
        long reference,
        long firstVertex,
        long boundaryVertexCount,
        long vertexCount,
        long firstTriangle,
        long triangleCount,
        boolean transition) {}
