package fr.vriege.beyondthestar.platform.minecraft.testkit;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.world.coordinate.MinecraftNavigationCoordinates;
import fr.vriege.beyondthestar.platform.minecraft.world.coordinate.NavigationVector;
import org.junit.jupiter.api.Test;

final class MinecraftNavigationCoordinatesTest {
    @Test
    void preservesFiniteComponentBitsAcrossBothCoordinateSystems() {
        double[] values = {
            -Double.MAX_VALUE,
            -Double.MIN_NORMAL,
            -Double.MIN_VALUE,
            -1.0,
            -0.0,
            0.0,
            Double.MIN_VALUE,
            Double.MIN_NORMAL,
            1.0,
            Double.MAX_VALUE
        };
        for (double x : values) {
            for (double y : values) {
                for (double z : values) {
                    WorldVector world = new WorldVector(x, y, z);
                    NavigationVector nativeVector = MinecraftNavigationCoordinates.toNavigation(world);
                    assertEquals(Double.doubleToRawLongBits(x), Double.doubleToRawLongBits(nativeVector.x()));
                    assertEquals(Double.doubleToRawLongBits(z), Double.doubleToRawLongBits(nativeVector.y()));
                    assertEquals(Double.doubleToRawLongBits(y), Double.doubleToRawLongBits(nativeVector.z()));
                    assertEquals(world, MinecraftNavigationCoordinates.toMinecraft(nativeVector));
                    assertEquals(
                            new NavigationVector(x, y, z),
                            MinecraftNavigationCoordinates.toNavigation(
                                    MinecraftNavigationCoordinates.toMinecraft(new NavigationVector(x, y, z))));
                }
            }
        }
    }

    @Test
    void rejectsEachNonFiniteComponentWithTheExistingMessage() {
        for (double invalid : new double[] {
            Double.NEGATIVE_INFINITY,
            Double.POSITIVE_INFINITY,
            Double.NaN,
            Double.longBitsToDouble(0x7ff0000000000001L),
            Double.longBitsToDouble(0xfff800000000002aL)
        }) {
            for (int axis = 0; axis < 3; axis++) {
                double[] components = {1.0, 2.0, 3.0};
                components[axis] = invalid;
                assertEquals(
                        "vector components must be finite",
                        assertThrows(
                                        IllegalArgumentException.class,
                                        () -> new WorldVector(components[0], components[1], components[2]))
                                .getMessage());
                assertEquals(
                        "vector components must be finite",
                        assertThrows(
                                        IllegalArgumentException.class,
                                        () -> new NavigationVector(components[0], components[1], components[2]))
                                .getMessage());
            }
        }
    }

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
