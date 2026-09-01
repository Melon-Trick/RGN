package fr.vriege.beyondthestar.platform.minecraft.world.coordinate;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;

public final class MinecraftNavigationCoordinates {
    private MinecraftNavigationCoordinates() {}

    public static NavigationVector toNavigation(WorldVector minecraft) {
        return new NavigationVector(minecraft.x(), minecraft.z(), minecraft.y());
    }

    public static WorldVector toMinecraft(NavigationVector navigation) {
        return new WorldVector(navigation.x(), navigation.z(), navigation.y());
    }

    /**
     * Converts a Minecraft Y-up triangle soup to the native Z-up coordinate system.
     *
     * <p>Exchanging the Y and Z axes changes handedness, so every triangle also reverses its
     * winding. Omitting that reversal turns walkable floors into downward-facing surfaces.</p>
     *
     * @param minecraft complete XYZ triangle coordinates in Minecraft world space
     * @return an independent XYZ triangle array in native navigation space
     */
    public static float[] toNavigationTriangleSoup(float[] minecraft) {
        if (minecraft.length == 0 || minecraft.length % 9 != 0) {
            throw new IllegalArgumentException("triangle soup must contain complete triangles");
        }
        float[] navigation = new float[minecraft.length];
        for (int triangle = 0; triangle < minecraft.length; triangle += 9) {
            copyVertex(minecraft, triangle, navigation, triangle);
            copyVertex(minecraft, triangle + 6, navigation, triangle + 3);
            copyVertex(minecraft, triangle + 3, navigation, triangle + 6);
        }
        return navigation;
    }

    private static void copyVertex(float[] source, int sourceOffset, float[] target, int targetOffset) {
        target[targetOffset] = source[sourceOffset];
        target[targetOffset + 1] = source[sourceOffset + 2];
        target[targetOffset + 2] = source[sourceOffset + 1];
    }
}
