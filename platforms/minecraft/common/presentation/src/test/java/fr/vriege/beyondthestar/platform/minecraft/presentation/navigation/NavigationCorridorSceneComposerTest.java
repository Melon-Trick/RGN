package fr.vriege.beyondthestar.platform.minecraft.presentation.navigation;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertSame;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationCorridorMesh;
import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationPhase;
import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationCorridorEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationStatusEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationTargetEvent;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldLine;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldPolyline;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldPrimitive;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldScene;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformRuntime;
import java.util.List;
import org.junit.jupiter.api.Test;

final class NavigationCorridorSceneComposerTest {
    @Test
    void buffersCannotBeMutatedAfterPublicationAndInvalidIndicesAreRejected() {
        float[] vertices = {0, 64, 0, 4, 64, 0, 4, 65, 4};
        int[] indices = {0, 1, 2};
        int[] cells = {0, 3, 0};
        var mesh = new NavigationCorridorMesh(17, vertices, indices, cells);
        vertices[0] = 99;
        indices[0] = 99;
        cells[0] = 99;
        assertEquals(0, mesh.vertex(0).x());
        assertEquals(0, mesh.triangleVertex(0, 0));
        assertEquals(0, mesh.firstBoundaryVertex(0));
        assertThrows(IllegalArgumentException.class, () -> new NavigationCorridorMesh(17, vertices, indices, cells));
    }

    private static NavigationCorridorMesh mesh() {
        return new NavigationCorridorMesh(
                17, new float[] {0, 64, 0, 4, 64, 0, 4, 65, 4, 0, 64, 4}, new int[] {0, 1, 2, 0, 2, 3}, new int[] {
                    0, 4, 0
                });
    }

    @Test
    void mediumUsesBoundariesAndHighUsesActualDetailEdgesWithoutInventingACenter() {
        var boundary = NavigationCorridorSceneComposer.boundaries(List.of(mesh()));
        assertEquals(1, boundary.primitives().size());
        assertTrue(boundary.primitives().getFirst() instanceof WorldPolyline);
        var detail = NavigationCorridorSceneComposer.detail(List.of(mesh()));
        assertEquals(5, detail.primitives().size(), "shared triangle edge must be emitted once");
        for (var primitive : detail.primitives()) {
            WorldLine line = (WorldLine) primitive;
            assertTrue(line.start().x() == 0 || line.start().x() == 4);
            assertTrue(line.end().x() == 0 || line.end().x() == 4);
        }
    }

    @Test
    void transitionCellsAreDiscontinuitiesNotWalkablePolygons() {
        var jump = new NavigationCorridorMesh(18, new float[] {0, 64, 0, 3, 65, 0}, new int[0], new int[] {0, 2, 1});
        var scene = NavigationCorridorSceneComposer.boundaries(List.of(jump));
        assertEquals(1, scene.primitives().size());
        assertTrue(scene.primitives().getFirst() instanceof WorldLine);
        assertTrue(NavigationCorridorSceneComposer.detail(List.of(jump))
                .primitives()
                .isEmpty());
    }

    @Test
    void selectedCorridorNeedsNoDebugSnapshotAndIgnoresStaleRequests() {
        var presenter = new NavigationDebugPresenter();
        var runtime = PlatformRuntime.builder().install(presenter).build();
        var status = new NavigationStatus(9, NavigationPhase.FOLLOWING_PATH, new WorldVector(4, 64, 4), "");
        runtime.publish(new NavigationStatusEvent(1, status));
        runtime.publish(new NavigationCorridorEvent(2, 8, List.of(mesh())));
        assertTrue(corridorPrimitives(presenter.scene()).isEmpty());
        runtime.publish(new NavigationCorridorEvent(3, 9, List.of(mesh())));
        var before = presenter.scene();
        assertEquals(1, corridorPrimitives(before).size());
        runtime.publish(new NavigationStatusEvent(4, status));
        assertSame(
                corridorPrimitives(before).getFirst(),
                corridorPrimitives(presenter.scene()).getFirst(),
                "dynamic HUD updates must reuse static corridor primitives");
        presenter.setLevel(NavigationDebugLevel.HIGH);
        assertEquals(6, corridorPrimitives(presenter.scene()).size());
        presenter.setLevel(NavigationDebugLevel.LOW);
        assertTrue(corridorPrimitives(presenter.scene()).isEmpty());
        runtime.publish(new NavigationTargetEvent(10, new WorldVector(8, 64, 8), 0.5));
        runtime.publish(new NavigationCorridorEvent(11, 9, List.of(mesh())));
        presenter.setLevel(NavigationDebugLevel.MEDIUM);
        assertTrue(
                corridorPrimitives(presenter.scene()).isEmpty(), "a new target must release previous corridor scenes");
    }

    private static List<WorldPrimitive> corridorPrimitives(WorldScene scene) {
        return scene.primitives().stream()
                .filter(primitive -> (primitive instanceof WorldPolyline line
                                && line.color() == NavigationMeshSceneComposer.CORRIDOR_COLOR)
                        || (primitive instanceof WorldLine edge
                                && edge.color() == NavigationMeshSceneComposer.CORRIDOR_COLOR))
                .toList();
    }
}
