package fr.vriege.beyondthestar.platform.minecraft.world;

import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;

/** Central axis conversion: Minecraft (X,Y-up,Z) to navigation (X,Y,Z-up). */
public final class MinecraftNavigationCoordinates {
    private MinecraftNavigationCoordinates() {}

    public static NavigationVector toNavigation(WorldVector minecraft) {
        return new NavigationVector(minecraft.x(), minecraft.z(), minecraft.y());
    }

    public static WorldVector toMinecraft(NavigationVector navigation) {
        return new WorldVector(navigation.x(), navigation.z(), navigation.y());
    }
}
