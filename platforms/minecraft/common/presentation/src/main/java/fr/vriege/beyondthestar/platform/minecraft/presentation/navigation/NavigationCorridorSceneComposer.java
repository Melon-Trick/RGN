package fr.vriege.beyondthestar.platform.minecraft.presentation.navigation;

import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationCorridorMesh;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldRenderDepth;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldScene;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;

/** Builds cached display geometry once per route, not once per camera/player frame. */
final class NavigationCorridorSceneComposer {
    private static final WorldVector DISPLAY_LIFT = new WorldVector(0, 0.075, 0);

    private NavigationCorridorSceneComposer() {}

    static WorldScene boundaries(List<NavigationCorridorMesh> corridors) {
        var scene = WorldScene.builder();
        for (var mesh : corridors) {
            for (int cell = 0; cell < mesh.cellCount(); ++cell) {
                int first = mesh.firstBoundaryVertex(cell);
                int count = mesh.boundaryVertexCount(cell);
                if (mesh.transition(cell)) {
                    scene.line(
                            mesh.vertex(first).add(DISPLAY_LIFT),
                            mesh.vertex(first + 1).add(DISPLAY_LIFT),
                            0xFFFF9F43,
                            2,
                            WorldRenderDepth.ALWAYS_ON_TOP);
                    continue;
                }
                ArrayList<WorldVector> boundary = new ArrayList<>(count + 1);
                for (int index = 0; index < count; ++index) {
                    boundary.add(mesh.vertex(first + index).add(DISPLAY_LIFT));
                }
                boundary.add(boundary.getFirst());
                scene.polyline(boundary, NavigationMeshSceneComposer.CORRIDOR_COLOR, 2, WorldRenderDepth.ALWAYS_ON_TOP);
            }
        }
        return scene.build();
    }

    static WorldScene detail(List<NavigationCorridorMesh> corridors) {
        var scene = WorldScene.builder();
        for (var mesh : corridors) {
            HashSet<Long> edges = new HashSet<>();
            for (int triangle = 0; triangle < mesh.triangleCount(); ++triangle) {
                for (int corner = 0; corner < 3; ++corner) {
                    int a = mesh.triangleVertex(triangle, corner);
                    int b = mesh.triangleVertex(triangle, (corner + 1) % 3);
                    long edge = ((long) Math.min(a, b) << 32) | Integer.toUnsignedLong(Math.max(a, b));
                    if (edges.add(edge)) {
                        scene.line(
                                mesh.vertex(a).add(DISPLAY_LIFT),
                                mesh.vertex(b).add(DISPLAY_LIFT),
                                NavigationMeshSceneComposer.CORRIDOR_COLOR,
                                1,
                                WorldRenderDepth.ALWAYS_ON_TOP);
                    }
                }
            }
        }
        return scene.build();
    }
}
