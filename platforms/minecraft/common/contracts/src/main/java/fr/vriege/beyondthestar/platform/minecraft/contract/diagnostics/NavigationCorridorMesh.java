package fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;

/**
 * Immutable query-selected geometry in Minecraft coordinates. Flat buffers avoid one retained
 * object per vertex/triangle. Cells use triples (first vertex, boundary count, transition flag).
 * This is display evidence, not a route reconstructed from last-query debug annotations.
 */
public final class NavigationCorridorMesh {
    private final long source;
    private final float[] vertices;
    private final int[] triangles;
    private final int[] cells;

    public NavigationCorridorMesh(long source, float[] vertices, int[] triangles, int[] cells) {
        if (source == 0 || vertices.length % 3 != 0 || triangles.length % 3 != 0 || cells.length % 3 != 0) {
            throw new IllegalArgumentException("invalid selected corridor buffers");
        }
        this.source = source;
        this.vertices = vertices.clone();
        this.triangles = triangles.clone();
        this.cells = cells.clone();
        for (float coordinate : this.vertices) {
            if (!Float.isFinite(coordinate)) {
                throw new IllegalArgumentException("corridor coordinates must be finite");
            }
        }
        for (int vertex : this.triangles) {
            if (vertex < 0 || vertex >= vertexCount()) {
                throw new IllegalArgumentException("corridor triangle index is out of bounds");
            }
        }
        for (int cell = 0; cell < cellCount(); ++cell) {
            int first = firstBoundaryVertex(cell);
            int count = boundaryVertexCount(cell);
            int transition = this.cells[cell * 3 + 2];
            if (first < 0
                    || first > vertexCount()
                    || count > vertexCount() - first
                    || (transition != 0 && transition != 1)
                    || (transition == 1 ? count != 2 : count < 3)) {
                throw new IllegalArgumentException("invalid corridor cell boundary");
            }
        }
    }

    public long source() {
        return source;
    }

    public int vertexCount() {
        return vertices.length / 3;
    }

    public int triangleCount() {
        return triangles.length / 3;
    }

    public int cellCount() {
        return cells.length / 3;
    }

    public WorldVector vertex(int index) {
        java.util.Objects.checkIndex(index, vertexCount());
        int offset = index * 3;
        return new WorldVector(vertices[offset], vertices[offset + 1], vertices[offset + 2]);
    }

    public int triangleVertex(int triangle, int corner) {
        java.util.Objects.checkIndex(triangle, triangleCount());
        java.util.Objects.checkIndex(corner, 3);
        return triangles[triangle * 3 + corner];
    }

    public int firstBoundaryVertex(int cell) {
        java.util.Objects.checkIndex(cell, cellCount());
        return cells[cell * 3];
    }

    public int boundaryVertexCount(int cell) {
        java.util.Objects.checkIndex(cell, cellCount());
        return cells[cell * 3 + 1];
    }

    public boolean transition(int cell) {
        java.util.Objects.checkIndex(cell, cellCount());
        return cells[cell * 3 + 2] != 0;
    }
}
