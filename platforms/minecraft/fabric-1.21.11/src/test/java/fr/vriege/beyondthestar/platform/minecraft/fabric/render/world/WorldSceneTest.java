package fr.vriege.beyondthestar.platform.minecraft.fabric.render.world;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;

import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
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
}
