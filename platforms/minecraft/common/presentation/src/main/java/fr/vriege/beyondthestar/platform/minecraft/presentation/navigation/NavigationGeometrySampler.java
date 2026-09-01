package fr.vriege.beyondthestar.platform.minecraft.presentation.navigation;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldRenderDepth;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldTriangle;
import java.util.ArrayList;
import java.util.List;

/** Builds bounded immutable render batches from potentially large triangle soups. */
final class NavigationGeometrySampler {
    private NavigationGeometrySampler() {}

    static List<WorldTriangle> diagnostic(float[] triangles, int color) {
        List<WorldTriangle> result = new ArrayList<>(triangles.length / 9);
        for (int index = 0; index < triangles.length; index += 9) {
            result.add(new WorldTriangle(
                    vector(triangles, index),
                    vector(triangles, index + 3),
                    vector(triangles, index + 6),
                    color,
                    1.0F,
                    WorldRenderDepth.ALWAYS_ON_TOP));
        }
        return List.copyOf(result);
    }

    static List<WorldTriangle> captured(float[] triangles, int maximumTriangles, int color) {
        int triangleCount = triangles.length / 9;
        int faceCount = (triangleCount + 1) / 2;
        int selectedFaceCount = Math.min(faceCount, Math.max(1, maximumTriangles / 2));
        List<WorldTriangle> result = new ArrayList<>(Math.min(triangleCount, selectedFaceCount * 2));
        for (int selectedFace = 0; selectedFace < selectedFaceCount; ++selectedFace) {
            int faceIndex = faceCount <= selectedFaceCount
                    ? selectedFace
                    : (int) ((long) selectedFace * faceCount / selectedFaceCount);
            int firstTriangle = faceIndex * 2;
            result.add(triangle(triangles, firstTriangle, color));
            if (firstTriangle + 1 < triangleCount && result.size() < maximumTriangles) {
                result.add(triangle(triangles, firstTriangle + 1, color));
            }
        }
        return List.copyOf(result);
    }

    private static WorldTriangle triangle(float[] triangles, int triangleIndex, int color) {
        int offset = triangleIndex * 9;
        return new WorldTriangle(
                vector(triangles, offset),
                vector(triangles, offset + 3),
                vector(triangles, offset + 6),
                color,
                0.65F,
                WorldRenderDepth.DEPTH_TESTED);
    }

    private static WorldVector vector(float[] values, int offset) {
        return new WorldVector(values[offset], values[offset + 1], values[offset + 2]);
    }
}
