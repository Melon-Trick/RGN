package fr.vriege.beyondthestar.platform.minecraft.testkit;

import static org.junit.jupiter.api.Assertions.assertEquals;

import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.world.MinecraftNavigationCoordinates;
import org.junit.jupiter.api.Test;

final class MinecraftNavigationCoordinatesTest {
    @Test
    void roundTripsMinecraftCoordinatesExactly() {
        WorldVector original = new WorldVector(17.25, -42.0, 999.5);

        WorldVector restored =
                MinecraftNavigationCoordinates.toMinecraft(MinecraftNavigationCoordinates.toNavigation(original));

        assertEquals(original, restored);
    }
}
