package fr.vriege.beyondthestar.platform.minecraft.api;

import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationSmoothingProfile;
import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.fabric.bootstrap.BeyondTheStarsMinecraftClient;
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

    public static long previewTo(double x, double y, double z) {
        return previewTo(new WorldVector(x, y, z), DEFAULT_ARRIVAL_TOLERANCE);
    }

    public static long previewTo(WorldVector target, double arrivalTolerance) {
        return BeyondTheStarsMinecraftClient.instance().runtime().previewTo(target, arrivalTolerance);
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

    public static RotationSmoothingProfile cameraYawProfile() {
        return BeyondTheStarsMinecraftClient.instance().cameraControl().yawProfile();
    }

    public static RotationSmoothingProfile cameraPitchProfile() {
        return BeyondTheStarsMinecraftClient.instance().cameraControl().pitchProfile();
    }

    public static void setCameraProfile(RotationSmoothingProfile profile) {
        BeyondTheStarsMinecraftClient.instance().cameraControl().setProfile(profile);
    }

    public static void setCameraYawProfile(RotationSmoothingProfile profile) {
        BeyondTheStarsMinecraftClient.instance().cameraControl().setProfiles(profile, cameraPitchProfile());
    }

    public static void setCameraPitchProfile(RotationSmoothingProfile profile) {
        BeyondTheStarsMinecraftClient.instance().cameraControl().setProfiles(cameraYawProfile(), profile);
    }
}
