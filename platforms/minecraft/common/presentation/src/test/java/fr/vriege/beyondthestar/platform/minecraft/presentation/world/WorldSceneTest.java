package fr.vriege.beyondthestar.platform.minecraft.presentation.world;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.ArrayList;
import java.util.List;
import org.junit.jupiter.api.Test;

final class WorldSceneTest {
    @Test
    void scenesAndPolylinesOwnTheirInputCollections() {
        List<WorldVector> points = new ArrayList<>(List.of(WorldVector.ZERO, new WorldVector(1.0, 2.0, 3.0)));
        WorldScene scene = WorldScene.builder()
                .polyline(points, 0xFFFFFFFF, 2.0F, WorldRenderDepth.DEPTH_TESTED)
                .build();
        points.clear();

        WorldPolyline polyline = (WorldPolyline) scene.primitives().getFirst();
        assertEquals(2, polyline.points().size());
        assertThrows(
                UnsupportedOperationException.class, () -> scene.primitives().clear());
    }

    @Test
    void boxesAndTrianglesDeriveReadableTranslucentFills() {
        WorldScene scene = WorldScene.builder()
                .box(WorldVector.ZERO, new WorldVector(1.0, 1.0, 1.0), 0xFF34D5FF, 2.0F, WorldRenderDepth.DEPTH_TESTED)
                .triangle(
                        WorldVector.ZERO,
                        new WorldVector(1.0, 0.0, 0.0),
                        new WorldVector(0.0, 0.0, 1.0),
                        0xFFFFB020,
                        1.0F,
                        WorldRenderDepth.DEPTH_TESTED)
                .build();

        assertEquals(0x2834D5FF, ((WorldBox) scene.primitives().get(0)).fillColor());
        assertEquals(0x20FFB020, ((WorldTriangle) scene.primitives().get(1)).fillColor());
    }
}
