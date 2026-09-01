package fr.vriege.beyondthestar.platform.minecraft.testkit;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.world.coordinate.MinecraftNavigationCoordinates;
import org.junit.jupiter.api.Test;

final class MinecraftNavigationCoordinatesTest {
    @Test
    void roundTripsMinecraftCoordinatesExactly() {
        WorldVector original = new WorldVector(17.25, -42.0, 999.5);

        WorldVector restored =
                MinecraftNavigationCoordinates.toMinecraft(MinecraftNavigationCoordinates.toNavigation(original));

        assertEquals(original, restored);
    }

    @Test
    void preservesUpwardTriangleOrientationAcrossTheHandednessChange() {
        float[] minecraft = {
            0.0F, 2.0F, 0.0F,
            0.0F, 2.0F, 1.0F,
            1.0F, 2.0F, 1.0F
        };

        float[] navigation = MinecraftNavigationCoordinates.toNavigationTriangleSoup(minecraft);
        float abX = navigation[3] - navigation[0];
        float abY = navigation[4] - navigation[1];
        float acX = navigation[6] - navigation[0];
        float acY = navigation[7] - navigation[1];
        float upwardNormalZ = abX * acY - abY * acX;

        assertTrue(upwardNormalZ > 0.0F);
        assertEquals(2.0F, navigation[2]);
        assertEquals(2.0F, navigation[5]);
        assertEquals(2.0F, navigation[8]);
    }
}
