package fr.vriege.beyondthestar.platform.minecraft.fabric.bootstrap;

import fr.vriege.beyondthestar.BeyondTheStars;
import fr.vriege.beyondthestar.platform.minecraft.camera.config.CameraFollowConfig;
import fr.vriege.beyondthestar.platform.minecraft.camera.module.CameraControlModule;
import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.report.NavigationFailureReporter;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.sink.JsonFailureReportSink;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationFailureReportPublishedEvent;
import fr.vriege.beyondthestar.platform.minecraft.fabric.actuation.FabricCameraActuator;
import fr.vriege.beyondthestar.platform.minecraft.fabric.actuation.FabricMovementActuator;
import fr.vriege.beyondthestar.platform.minecraft.fabric.capture.FabricWorldCaptureModule;
import fr.vriege.beyondthestar.platform.minecraft.fabric.command.FabricNavigationCommands;
import fr.vriege.beyondthestar.platform.minecraft.fabric.config.NavigationSettingsStore;
import fr.vriege.beyondthestar.platform.minecraft.fabric.input.PlatformClientInput;
import fr.vriege.beyondthestar.platform.minecraft.fabric.player.FabricPlayerFrameReader;
import fr.vriege.beyondthestar.platform.minecraft.fabric.render.FabricNavigationDebugRenderer;
import fr.vriege.beyondthestar.platform.minecraft.movement.control.MovementControlModule;
import fr.vriege.beyondthestar.platform.minecraft.navigation.bootstrap.NativeLibraryBootstrap;
import fr.vriege.beyondthestar.platform.minecraft.navigation.config.MinecraftPlayerProfile;
import fr.vriege.beyondthestar.platform.minecraft.navigation.config.RouteFollowerConfig;
import fr.vriege.beyondthestar.platform.minecraft.navigation.following.NativeRouteFollower;
import fr.vriege.beyondthestar.platform.minecraft.navigation.session.MinecraftNavigationModule;
import fr.vriege.beyondthestar.platform.minecraft.presentation.navigation.NavigationDebugPresenter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformRuntime;
import java.io.IOException;
import java.nio.file.Path;
import java.util.LinkedHashMap;
import java.util.Map;
import net.fabricmc.api.ClientModInitializer;
import net.fabricmc.fabric.api.client.event.lifecycle.v1.ClientLifecycleEvents;
import net.fabricmc.fabric.api.client.event.lifecycle.v1.ClientTickEvents;
import net.fabricmc.loader.api.FabricLoader;
import net.minecraft.client.Minecraft;
import net.minecraft.client.player.ClientInput;
import net.minecraft.client.player.LocalPlayer;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;

public final class BeyondTheStarsMinecraftClient implements ClientModInitializer {
    private static final Logger LOGGER = LoggerFactory.getLogger(BeyondTheStarsMinecraftClient.class);
    private static BeyondTheStarsMinecraftClient instance;

    private final FabricMovementActuator movementActuator = new FabricMovementActuator();
    private final FabricCameraActuator cameraActuator = new FabricCameraActuator();
    private final FabricPlayerFrameReader frameReader = new FabricPlayerFrameReader();
    private CameraControlModule cameraControl;
    private PlatformRuntime runtime;
    private NativeRouteFollower routeFollower;
    private MinecraftNavigationModule groundNavigation;
    private NavigationDebugPresenter navigationDebug;
    private NavigationFailureReportPublishedEvent latestFailureReport;
    private MinecraftNavigationSettings navigationSettings = MinecraftNavigationSettings.defaults();
    private Path navigationSettingsPath;
    private long tick;

    @Override
    public void onInitializeClient() {
        if (instance != null) {
            throw new IllegalStateException("Minecraft platform was initialized twice");
        }
        instance = this;
        navigationSettingsPath = FabricLoader.getInstance()
                .getConfigDir()
                .resolve("beyondthestars-navigation.properties")
                .toAbsolutePath()
                .normalize();
        navigationSettings = loadNavigationSettings(navigationSettingsPath);
        navigationDebug = new NavigationDebugPresenter();
        NativeComponents nativeComponents = createNativeComponents(navigationSettings, navigationDebug);
        routeFollower = nativeComponents == null ? null : nativeComponents.routeFollower;
        groundNavigation = nativeComponents == null ? null : nativeComponents.navigation;
        Path failureReportDirectory = FabricLoader.getInstance()
                .getGameDir()
                .resolve("beyondthestars")
                .resolve("failure-reports");
        NavigationFailureReporter failureReporter = new NavigationFailureReporter(
                new JsonFailureReportSink(failureReportDirectory),
                failureEnvironment(nativeComponents, navigationSettings),
                navigationSettings);
        cameraControl = new CameraControlModule(CameraFollowConfig.defaults());
        new FabricNavigationDebugRenderer(navigationDebug).install();
        PlatformRuntime.Builder builder = PlatformRuntime.builder()
                .install(new FabricWorldCaptureModule(navigationSettings.capture()))
                .install(failureReporter)
                .install(navigationDebug)
                .install(new MovementControlModule(navigationSettings.following()))
                .install(cameraControl)
                .install(movementActuator)
                .install(cameraActuator)
                .observe(NavigationFailureReportPublishedEvent.class, -2_000, this::onFailureReportPublished);
        if (routeFollower != null) {
            builder.install(routeFollower);
            builder.install(groundNavigation);
        }
        runtime = builder.build();

        ClientTickEvents.START_CLIENT_TICK.register(this::onStartTick);
        ClientLifecycleEvents.CLIENT_STOPPING.register(client -> close());
        FabricNavigationCommands.register();
    }

    public static BeyondTheStarsMinecraftClient instance() {
        if (instance == null) {
            throw new IllegalStateException("Minecraft platform is not initialized");
        }
        return instance;
    }

    public NativeRouteFollower routeFollower() {
        if (routeFollower == null) {
            throw new IllegalStateException("the BeyondTheStars native library is unavailable");
        }
        return routeFollower;
    }

    public PlatformRuntime runtime() {
        return runtime;
    }

    public NavigationStatus navigationStatus() {
        return groundNavigation == null ? NavigationStatus.idle() : groundNavigation.status();
    }

    public NavigationDebugPresenter navigationDebug() {
        return navigationDebug;
    }

    public CameraControlModule cameraControl() {
        return cameraControl;
    }

    public NavigationFailureReportPublishedEvent latestFailureReport() {
        return latestFailureReport;
    }

    public MinecraftNavigationSettings navigationSettings() {
        return navigationSettings;
    }

    public Path navigationSettingsPath() {
        return navigationSettingsPath;
    }

    private void onStartTick(Minecraft client) {
        LocalPlayer player = client.player;
        if (player == null) {
            return;
        }
        ensureInputDecorator(player);
        runtime.tick(frameReader.read(tick++, player));
    }

    private void ensureInputDecorator(LocalPlayer player) {
        if (player.input instanceof PlatformClientInput) {
            return;
        }
        player.input = new PlatformClientInput(player.input, movementActuator);
    }

    private static NativeComponents createNativeComponents(
            MinecraftNavigationSettings settings, NavigationDebugPresenter debugPresenter) {
        try {
            BeyondTheStars sdk = NativeLibraryBootstrap.load();
            LOGGER.info("Loaded BeyondTheStars native navigation {} from {}", sdk.version(), sdk.nativeLibrary());
            NativeRouteFollower movement = new NativeRouteFollower(
                    sdk,
                    MinecraftPlayerProfile.standard(),
                    MinecraftPlayerProfile.controller(settings.following()),
                    RouteFollowerConfig.defaults());
            return new NativeComponents(
                    sdk,
                    movement,
                    new MinecraftNavigationModule(
                            sdk,
                            movement,
                            settings,
                            () -> debugPresenter
                                    .level()
                                    .includes(
                                            fr.vriege.beyondthestar.platform.minecraft.presentation.navigation
                                                    .NavigationDebugLevel.MEDIUM)));
        } catch (RuntimeException | LinkageError failure) {
            LOGGER.warn("BeyondTheStars native navigation is unavailable; the Fabric hook remains idle", failure);
            return null;
        }
    }

    private void onFailureReportPublished(
            NavigationFailureReportPublishedEvent event,
            fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher publisher) {
        latestFailureReport = event;
        if (event.persisted()) {
            LOGGER.error("Navigation failure report {} saved to {}", event.reportId(), event.destination());
        } else {
            LOGGER.error("Navigation failure report {} could not be saved: {}", event.reportId(), event.detail());
        }
    }

    private static Map<String, String> failureEnvironment(
            NativeComponents nativeComponents, MinecraftNavigationSettings settings) {
        Map<String, String> environment = new LinkedHashMap<>();
        environment.put("minecraftVersion", modVersion("minecraft"));
        environment.put("fabricLoaderVersion", modVersion("fabricloader"));
        environment.put("modVersion", modVersion("beyond_the_stars_navigation"));
        environment.put("javaVersion", System.getProperty("java.version", "unknown"));
        environment.put(
                "os",
                System.getProperty("os.name", "unknown") + " "
                        + System.getProperty("os.version", "unknown") + " "
                        + System.getProperty("os.arch", "unknown"));
        if (nativeComponents != null) {
            environment.put("nativeVersion", nativeComponents.sdk.version().toString());
            environment.put(
                    "nativeLibrary", nativeComponents.sdk.nativeLibrary().toString());
        }
        settings.properties().forEach((key, value) -> environment.put("navigation." + key, value));
        return environment;
    }

    private static MinecraftNavigationSettings loadNavigationSettings(Path path) {
        try {
            NavigationSettingsStore.LoadResult result = NavigationSettingsStore.loadOrCreate(path);
            for (String warning : result.warnings()) {
                LOGGER.warn("Navigation configuration: {}", warning);
            }
            LOGGER.info("Loaded BeyondTheStars navigation settings from {}", result.path());
            return result.settings();
        } catch (IOException | RuntimeException failure) {
            LOGGER.error("Could not load {}; safe defaults will be used", path, failure);
            return MinecraftNavigationSettings.defaults();
        }
    }

    private static String modVersion(String id) {
        return FabricLoader.getInstance()
                .getModContainer(id)
                .map(container -> container.getMetadata().getVersion().getFriendlyString())
                .orElse("unknown");
    }

    private void close() {
        if (groundNavigation != null) {
            groundNavigation.close();
            groundNavigation = null;
        }
        if (routeFollower != null) {
            routeFollower.close();
            routeFollower = null;
        }
        restoreVanillaInput(Minecraft.getInstance().player);
        latestFailureReport = null;
        instance = null;
    }

    private record NativeComponents(
            BeyondTheStars sdk, NativeRouteFollower routeFollower, MinecraftNavigationModule navigation) {}

    private static void restoreVanillaInput(LocalPlayer player) {
        if (player != null && player.input instanceof PlatformClientInput decorated) {
            ClientInput original = decorated.delegate();
            player.input = original;
        }
    }
}
