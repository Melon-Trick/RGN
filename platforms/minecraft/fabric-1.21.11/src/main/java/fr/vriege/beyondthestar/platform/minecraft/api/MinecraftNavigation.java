package fr.vriege.beyondthestar.platform.minecraft.api;

import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.fabric.BeyondTheStarsMinecraftClient;
import fr.vriege.beyondthestar.platform.minecraft.presentation.navigation.NavigationDebugLevel;

public final class MinecraftNavigation {
    private static final double DEFAULT_ARRIVAL_TOLERANCE = 0.35;

    private MinecraftNavigation() {}

    public static long navigateTo(double x, double y, double z) {
        return navigateTo(new WorldVector(x, y, z), DEFAULT_ARRIVAL_TOLERANCE);
    }

    public static long navigateTo(WorldVector target, double arrivalTolerance) {
        return BeyondTheStarsMinecraftClient.instance().runtime().navigateTo(target, arrivalTolerance);
    }

    public static long stop() {
        return BeyondTheStarsMinecraftClient.instance().runtime().stopNavigation();
    }

    public static NavigationStatus status() {
        return BeyondTheStarsMinecraftClient.instance().navigationStatus();
    }

    public static boolean debugEnabled() {
        return BeyondTheStarsMinecraftClient.instance().navigationDebug().enabled();
    }

    public static boolean toggleDebug() {
        return BeyondTheStarsMinecraftClient.instance().navigationDebug().toggle();
    }

    public static boolean setDebugEnabled(boolean enabled) {
        return BeyondTheStarsMinecraftClient.instance().navigationDebug().setEnabled(enabled);
    }

    public static NavigationDebugLevel debugLevel() {
        return BeyondTheStarsMinecraftClient.instance().navigationDebug().level();
    }

    public static NavigationDebugLevel setDebugLevel(NavigationDebugLevel level) {
        return BeyondTheStarsMinecraftClient.instance().navigationDebug().setLevel(level);
    }
}
