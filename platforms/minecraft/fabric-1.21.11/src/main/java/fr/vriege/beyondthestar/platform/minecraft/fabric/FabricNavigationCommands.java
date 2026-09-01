package fr.vriege.beyondthestar.platform.minecraft.fabric;

import com.mojang.brigadier.arguments.DoubleArgumentType;
import fr.vriege.beyondthestar.platform.minecraft.api.MinecraftNavigation;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.presentation.navigation.NavigationDebugLevel;
import net.fabricmc.fabric.api.client.command.v2.ClientCommandManager;
import net.fabricmc.fabric.api.client.command.v2.ClientCommandRegistrationCallback;
import net.minecraft.client.Minecraft;
import net.minecraft.network.chat.Component;
import net.minecraft.world.phys.HitResult;

public final class FabricNavigationCommands {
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

    private static String format(double x, double y, double z) {
        return String.format(java.util.Locale.ROOT, "%.2f %.2f %.2f", x, y, z);
    }

    private static void feedback(String message) {
        Minecraft minecraft = Minecraft.getInstance();
        if (minecraft.player != null) {
            minecraft.player.displayClientMessage(Component.literal(message), false);
        }
    }
}
