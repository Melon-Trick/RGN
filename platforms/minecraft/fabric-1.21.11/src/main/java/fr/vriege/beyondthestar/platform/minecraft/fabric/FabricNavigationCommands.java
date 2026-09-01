package fr.vriege.beyondthestar.platform.minecraft.fabric;

import com.mojang.brigadier.arguments.DoubleArgumentType;
import com.mojang.brigadier.arguments.StringArgumentType;
import fr.vriege.beyondthestar.platform.minecraft.api.MinecraftNavigation;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.EasingCurve;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationSmoothingMode;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationSmoothingProfile;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.presentation.navigation.NavigationDebugLevel;
import java.util.Arrays;
import java.util.Locale;
import net.fabricmc.fabric.api.client.command.v2.ClientCommandManager;
import net.fabricmc.fabric.api.client.command.v2.ClientCommandRegistrationCallback;
import net.minecraft.client.Minecraft;
import net.minecraft.commands.SharedSuggestionProvider;
import net.minecraft.network.chat.Component;
import net.minecraft.world.phys.HitResult;

public final class FabricNavigationCommands {
    private static final String[] CAMERA_STRATEGIES = Arrays.stream(RotationSmoothingMode.values())
            .map(value -> value.name().toLowerCase(Locale.ROOT))
            .toArray(String[]::new);
    private static final String[] EASING_CURVES = Arrays.stream(EasingCurve.values())
            .map(value -> value.name().toLowerCase(Locale.ROOT))
            .toArray(String[]::new);

    private FabricNavigationCommands() {}

    public static void register() {
        ClientCommandRegistrationCallback.EVENT.register((dispatcher, registryAccess) ->
                dispatcher.register(ClientCommandManager.literal("bts")
                        .then(ClientCommandManager.literal("goal")
                                .then(ClientCommandManager.argument("x", DoubleArgumentType.doubleArg())
                                        .then(ClientCommandManager.argument("y", DoubleArgumentType.doubleArg())
                                                .then(ClientCommandManager.argument("z", DoubleArgumentType.doubleArg())
                                                        .executes(context -> navigate(
                                                                DoubleArgumentType.getDouble(context, "x"),
                                                                DoubleArgumentType.getDouble(context, "y"),
                                                                DoubleArgumentType.getDouble(context, "z"))))))
                                .then(ClientCommandManager.literal("look").executes(context -> navigateLook())))
                        .then(ClientCommandManager.literal("stop").executes(context -> stop()))
                        .then(ClientCommandManager.literal("debug")
                                .executes(context -> debugStatus())
                                .then(ClientCommandManager.literal("high")
                                        .executes(context -> setDebug(NavigationDebugLevel.HIGH)))
                                .then(ClientCommandManager.literal("medium")
                                        .executes(context -> setDebug(NavigationDebugLevel.MEDIUM)))
                                .then(ClientCommandManager.literal("low")
                                        .executes(context -> setDebug(NavigationDebugLevel.LOW)))
                                .then(ClientCommandManager.literal("none")
                                        .executes(context -> setDebug(NavigationDebugLevel.NONE))))
                        .then(ClientCommandManager.literal("camera")
                                .executes(context -> cameraStatus())
                                .then(ClientCommandManager.literal("strategy")
                                        .then(ClientCommandManager.argument("mode", StringArgumentType.word())
                                                .suggests((context, builder) -> SharedSuggestionProvider.suggest(
                                                        Arrays.asList(CAMERA_STRATEGIES), builder))
                                                .executes(context -> setCameraStrategy(
                                                        CameraAxis.BOTH,
                                                        StringArgumentType.getString(context, "mode")))))
                                .then(ClientCommandManager.literal("yaw")
                                        .then(ClientCommandManager.argument("mode", StringArgumentType.word())
                                                .suggests((context, builder) -> SharedSuggestionProvider.suggest(
                                                        Arrays.asList(CAMERA_STRATEGIES), builder))
                                                .executes(context -> setCameraStrategy(
                                                        CameraAxis.YAW,
                                                        StringArgumentType.getString(context, "mode")))))
                                .then(ClientCommandManager.literal("pitch")
                                        .then(ClientCommandManager.argument("mode", StringArgumentType.word())
                                                .suggests((context, builder) -> SharedSuggestionProvider.suggest(
                                                        Arrays.asList(CAMERA_STRATEGIES), builder))
                                                .executes(context -> setCameraStrategy(
                                                        CameraAxis.PITCH,
                                                        StringArgumentType.getString(context, "mode")))))
                                .then(ClientCommandManager.literal("easing")
                                        .then(ClientCommandManager.argument("curve", StringArgumentType.word())
                                                .suggests((context, builder) -> SharedSuggestionProvider.suggest(
                                                        Arrays.asList(EASING_CURVES), builder))
                                                .then(ClientCommandManager.argument(
                                                                "duration", DoubleArgumentType.doubleArg(0.05, 10.0))
                                                        .executes(context -> setCameraEasing(
                                                                StringArgumentType.getString(context, "curve"),
                                                                DoubleArgumentType.getDouble(context, "duration"))))))
                                .then(ClientCommandManager.literal("spring")
                                        .then(ClientCommandManager.argument(
                                                        "frequency", DoubleArgumentType.doubleArg(0.1, 20.0))
                                                .then(ClientCommandManager.argument(
                                                                "damping", DoubleArgumentType.doubleArg(0.0, 4.0))
                                                        .executes(context -> setCameraSpring(
                                                                DoubleArgumentType.getDouble(context, "frequency"),
                                                                DoubleArgumentType.getDouble(context, "damping")))))))
                        .then(ClientCommandManager.literal("status").executes(context -> status()))
                        .then(ClientCommandManager.literal("report").executes(context -> report()))));
    }

    private static int navigate(double x, double y, double z) {
        long request = MinecraftNavigation.navigateTo(x, y, z);
        feedback("BeyondTheStars goal #" + request + " -> " + format(x, y, z));
        return 1;
    }

    private static int navigateLook() {
        Minecraft minecraft = Minecraft.getInstance();
        HitResult hit = minecraft.hitResult;
        if (hit == null || hit.getType() == HitResult.Type.MISS) {
            feedback("No target under the crosshair");
            return 0;
        }
        return navigate(hit.getLocation().x, hit.getLocation().y, hit.getLocation().z);
    }

    private static int stop() {
        MinecraftNavigation.stop();
        feedback("BeyondTheStars navigation stopped");
        return 1;
    }

    private static int status() {
        NavigationStatus status = MinecraftNavigation.status();
        feedback("BeyondTheStars " + status.phase().name().toLowerCase()
                + (status.detail().isBlank() ? "" : " - " + status.detail()));
        return 1;
    }

    private static int report() {
        var report = BeyondTheStarsMinecraftClient.instance().latestFailureReport();
        if (report == null) {
            feedback("No BeyondTheStars failure report in this session");
            return 0;
        }
        if (!report.persisted()) {
            feedback("Report " + report.reportId() + " could not be saved: " + report.detail());
            return 0;
        }
        feedback("Report " + report.reportId() + " -> " + report.destination());
        return 1;
    }

    private static int debugStatus() {
        feedback("BeyondTheStars visual detail: "
                + MinecraftNavigation.debugLevel().name().toLowerCase(java.util.Locale.ROOT)
                + " (high|medium|low|none)");
        return 1;
    }

    private static int setDebug(NavigationDebugLevel level) {
        MinecraftNavigation.setDebugLevel(level);
        feedback("BeyondTheStars visual detail set to " + level.name().toLowerCase(java.util.Locale.ROOT));
        return 1;
    }

    private static int cameraStatus() {
        feedback("BeyondTheStars camera yaw=" + describe(MinecraftNavigation.cameraYawProfile()) + " pitch="
                + describe(MinecraftNavigation.cameraPitchProfile()));
        feedback("Use /bts camera strategy|yaw|pitch, easing or spring");
        return 1;
    }

    private static int setCameraStrategy(CameraAxis axis, String requestedMode) {
        RotationSmoothingMode mode;
        try {
            mode = RotationSmoothingMode.valueOf(normalizeName(requestedMode));
        } catch (IllegalArgumentException invalid) {
            feedback("Unknown camera strategy: " + requestedMode);
            return 0;
        }
        applyCameraProfile(axis, RotationSmoothingProfile.forMode(mode));
        feedback("BeyondTheStars " + axis.label + " camera strategy: " + requestedMode.toLowerCase(Locale.ROOT));
        return 1;
    }

    private static int setCameraEasing(String requestedCurve, double durationSeconds) {
        EasingCurve curve;
        try {
            curve = EasingCurve.valueOf(normalizeName(requestedCurve));
        } catch (IllegalArgumentException invalid) {
            feedback("Unknown easing curve: " + requestedCurve);
            return 0;
        }
        MinecraftNavigation.setCameraProfile(RotationSmoothingProfile.timed(curve, durationSeconds));
        feedback("BeyondTheStars camera easing: "
                + requestedCurve.toLowerCase(Locale.ROOT)
                + " over "
                + String.format(Locale.ROOT, "%.2fs", durationSeconds));
        return 1;
    }

    private static int setCameraSpring(double frequencyHertz, double dampingRatio) {
        MinecraftNavigation.setCameraProfile(RotationSmoothingProfile.spring(frequencyHertz, dampingRatio));
        feedback("BeyondTheStars camera spring: "
                + String.format(Locale.ROOT, "%.2fHz damping %.2f", frequencyHertz, dampingRatio));
        return 1;
    }

    private static void applyCameraProfile(CameraAxis axis, RotationSmoothingProfile profile) {
        switch (axis) {
            case BOTH -> MinecraftNavigation.setCameraProfile(profile);
            case YAW -> MinecraftNavigation.setCameraYawProfile(profile);
            case PITCH -> MinecraftNavigation.setCameraPitchProfile(profile);
        }
    }

    private static String describe(RotationSmoothingProfile profile) {
        return switch (profile.mode()) {
            case TIMED_EASING ->
                profile.mode().name().toLowerCase(Locale.ROOT)
                        + "/"
                        + profile.easingCurve().name().toLowerCase(Locale.ROOT)
                        + String.format(Locale.ROOT, "@%.2fs", profile.durationSeconds());
            case DAMPED_SPRING ->
                profile.mode().name().toLowerCase(Locale.ROOT)
                        + String.format(
                                Locale.ROOT, "@%.2fHz/%.2f", profile.naturalFrequencyHertz(), profile.dampingRatio());
            default -> profile.mode().name().toLowerCase(Locale.ROOT);
        };
    }

    private static String normalizeName(String value) {
        return value.trim().replace('-', '_').toUpperCase(Locale.ROOT);
    }

    private static String format(double x, double y, double z) {
        return String.format(java.util.Locale.ROOT, "%.2f %.2f %.2f", x, y, z);
    }

    private static void feedback(String message) {
        Minecraft minecraft = Minecraft.getInstance();
        if (minecraft.player != null) {
            minecraft.player.displayClientMessage(Component.literal(message), false);
        }
    }

    private enum CameraAxis {
        BOTH("camera"),
        YAW("yaw"),
        PITCH("pitch");

        private final String label;

        CameraAxis(String label) {
            this.label = label;
        }
    }
}
