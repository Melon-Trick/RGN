package fr.vriege.beyondthestar.platform.minecraft.fabric.command;

import fr.vriege.beyondthestar.platform.minecraft.api.MinecraftNavigation;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.EasingCurve;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationSmoothingMode;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationSmoothingProfile;
import fr.vriege.beyondthestar.platform.minecraft.command.CommandSpec;
import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.fabric.bootstrap.BeyondTheStarsMinecraftClient;
import fr.vriege.beyondthestar.platform.minecraft.presentation.navigation.NavigationDebugLevel;
import java.util.Arrays;
import java.util.Locale;
import net.minecraft.client.Minecraft;
import net.minecraft.network.chat.Component;
import net.minecraft.world.phys.HitResult;

public final class BeyondTheStarsCommandCatalog {
    private static final String[] CAMERA_STRATEGIES = Arrays.stream(RotationSmoothingMode.values())
            .map(value -> value.name().toLowerCase(Locale.ROOT))
            .toArray(String[]::new);
    private static final String[] EASING_CURVES = Arrays.stream(EasingCurve.values())
            .map(value -> value.name().toLowerCase(Locale.ROOT))
            .toArray(String[]::new);

    private BeyondTheStarsCommandCatalog() {}

    public static CommandSpec create() {
        return CommandSpec.literal("bts")
                .then(CommandSpec.literal("goal")
                        .then(CommandSpec.decimal("x")
                                .then(CommandSpec.decimal("y")
                                        .then(CommandSpec.decimal("z")
                                                .executes(command -> navigate(
                                                        command.decimal("x"),
                                                        command.decimal("y"),
                                                        command.decimal("z"))))))
                        .then(CommandSpec.literal("look").executes(command -> navigateLook())))
                .then(CommandSpec.literal("preview")
                        .then(CommandSpec.decimal("x")
                                .then(CommandSpec.decimal("y")
                                        .then(CommandSpec.decimal("z")
                                                .executes(command -> preview(
                                                        command.decimal("x"),
                                                        command.decimal("y"),
                                                        command.decimal("z"))))))
                        .then(CommandSpec.literal("look").executes(command -> previewLook())))
                .then(CommandSpec.literal("stop").executes(command -> stop()))
                .then(CommandSpec.literal("debug")
                        .executes(command -> debugStatus())
                        .then(CommandSpec.literal("high").executes(command -> setDebug(NavigationDebugLevel.HIGH)))
                        .then(CommandSpec.literal("medium").executes(command -> setDebug(NavigationDebugLevel.MEDIUM)))
                        .then(CommandSpec.literal("low").executes(command -> setDebug(NavigationDebugLevel.LOW)))
                        .then(CommandSpec.literal("none").executes(command -> setDebug(NavigationDebugLevel.NONE))))
                .then(CommandSpec.literal("camera")
                        .executes(command -> cameraStatus())
                        .then(cameraStrategy("strategy", CameraAxis.BOTH))
                        .then(cameraStrategy("yaw", CameraAxis.YAW))
                        .then(cameraStrategy("pitch", CameraAxis.PITCH))
                        .then(CommandSpec.literal("easing")
                                .then(CommandSpec.word("curve")
                                        .suggests(Arrays.asList(EASING_CURVES))
                                        .then(CommandSpec.decimal("duration", 0.05, 10.0)
                                                .executes(command -> setCameraEasing(
                                                        command.word("curve"), command.decimal("duration"))))))
                        .then(CommandSpec.literal("spring")
                                .then(CommandSpec.decimal("frequency", 0.1, 20.0)
                                        .then(CommandSpec.decimal("damping", 0.0, 4.0)
                                                .executes(command -> setCameraSpring(
                                                        command.decimal("frequency"), command.decimal("damping")))))))
                .then(CommandSpec.literal("status").executes(command -> status()))
                .then(CommandSpec.literal("config").executes(command -> configuration()))
                .then(CommandSpec.literal("report").executes(command -> report()))
                .build();
    }

    private static CommandSpec.Builder cameraStrategy(String literal, CameraAxis axis) {
        return CommandSpec.literal(literal)
                .then(CommandSpec.word("mode")
                        .suggests(Arrays.asList(CAMERA_STRATEGIES))
                        .executes(command -> setCameraStrategy(axis, command.word("mode"))));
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

    private static int preview(double x, double y, double z) {
        MinecraftNavigation.setDebugLevel(NavigationDebugLevel.HIGH);
        long request = MinecraftNavigation.previewTo(x, y, z);
        feedback("BeyondTheStars preview #" + request + " -> " + format(x, y, z) + " (visual only, movement disabled)");
        return 1;
    }

    private static int previewLook() {
        Minecraft minecraft = Minecraft.getInstance();
        HitResult hit = minecraft.hitResult;
        if (hit == null || hit.getType() == HitResult.Type.MISS) {
            feedback("No target under the crosshair");
            return 0;
        }
        return preview(hit.getLocation().x, hit.getLocation().y, hit.getLocation().z);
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

    private static int configuration() {
        BeyondTheStarsMinecraftClient platform = BeyondTheStarsMinecraftClient.instance();
        var settings = platform.navigationSettings();
        feedback("BeyondTheStars config: " + platform.navigationSettingsPath());
        feedback("capture: " + settings.capture().maximumTriangles() + " triangles, "
                + settings.capture().blocksPerTick() + " blocks/tick, "
                + settings.capture().maximumRouteChunks() + " route chunks");
        feedback("ground: cell " + settings.groundMesh().cellSize() + "x"
                + settings.groundMesh().cellHeight() + ", "
                + settings.groundMesh().maximumGeneratedLinks() + " links max, "
                + settings.groundMesh().maximumCellCount() + " cells max");
        feedback("Edit the file then restart the client to apply changes");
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
            minecraft.player.sendSystemMessage(Component.literal(message));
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
