package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.query.PathPoint;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.PlayerMovementCapabilities;
import java.util.List;
import org.junit.jupiter.api.Test;

final class MinecraftRouteCompilerTest {
    private static final Vec3 ZERO = new Vec3(0.0F, 0.0F, 0.0F);

    @Test
    void compilesAnExecutableMinecraftStep() {
        MinecraftRouteCompiler.CompiledRoute route = MinecraftRouteCompiler.compilePoints(
                List.of(point(0.0F, 0.0F, 0.0F), point(1.0F, 0.0F, 0.5F)), 0.3F, PlayerMovementCapabilities.vanilla());

        assertEquals(1, route.executionPlan().segments().size());
        assertEquals(
                MovementMode.STEP_UP,
                route.executionPlan().segments().getFirst().mode());
    }

    @Test
    void rejectsTheLongVerticalBridgeCapturedByTheFailureReport() {
        List<PathPoint> fabricatedBridge = List.of(point(397.6F, 112.6F, 99.1F), point(382.6F, 112.6F, 100.1F));

        assertThrows(
                IllegalArgumentException.class,
                () -> MinecraftRouteCompiler.compilePoints(
                        fabricatedBridge, 0.3F, PlayerMovementCapabilities.vanilla()));
    }

    private static PathPoint point(float x, float y, float z) {
        return new PathPoint(new Vec3(x, y, z), ZERO, ZERO, 1.0F, 4.0F);
    }
}
