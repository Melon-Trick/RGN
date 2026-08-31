package fr.vriege.beyondthestar.platform.minecraft.fabric;

import fr.vriege.beyondthestar.AgentProfile;
import fr.vriege.beyondthestar.BeyondTheStars;
import fr.vriege.beyondthestar.MovementControllerConfig;
import fr.vriege.beyondthestar.platform.minecraft.camera.CameraControlModule;
import fr.vriege.beyondthestar.platform.minecraft.camera.CameraFollowConfig;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.movement.MovementControlModule;
import fr.vriege.beyondthestar.platform.minecraft.nativebridge.NativeGroundNavigationModule;
import fr.vriege.beyondthestar.platform.minecraft.nativebridge.NativeLibraryBootstrap;
import fr.vriege.beyondthestar.platform.minecraft.nativebridge.NativeMovementConfig;
import fr.vriege.beyondthestar.platform.minecraft.nativebridge.NativeMovementModule;
import fr.vriege.beyondthestar.platform.minecraft.presentation.navigation.NavigationDebugPresenter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformRuntime;
import net.fabricmc.api.ClientModInitializer;
import net.fabricmc.fabric.api.client.event.lifecycle.v1.ClientLifecycleEvents;
import net.fabricmc.fabric.api.client.event.lifecycle.v1.ClientTickEvents;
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
    private PlatformRuntime runtime;
    private NativeMovementModule nativeMovement;
    private NativeGroundNavigationModule groundNavigation;
    private NavigationDebugPresenter navigationDebug;
    private long tick;

    @Override
    public void onInitializeClient() {
        if (instance != null) {
            throw new IllegalStateException("Minecraft platform was initialized twice");
        }
        instance = this;
        NativeComponents nativeComponents = createNativeComponents();
        nativeMovement = nativeComponents == null ? null : nativeComponents.movement;
        groundNavigation = nativeComponents == null ? null : nativeComponents.ground;
        navigationDebug = new NavigationDebugPresenter();
        new FabricNavigationDebugRenderer(navigationDebug).install();
        PlatformRuntime.Builder builder = PlatformRuntime.builder()
                .install(new FabricWorldCaptureModule())
                .install(navigationDebug)
                .install(new MovementControlModule())
                .install(new CameraControlModule(CameraFollowConfig.defaults()))
                .install(movementActuator)
                .install(cameraActuator);
        if (nativeMovement != null) {
            builder.install(nativeMovement);
            builder.install(groundNavigation);
        }
        runtime = builder.build();

        ClientTickEvents.START_CLIENT_TICK.register(this::onStartTick);
        ClientTickEvents.END_CLIENT_TICK.register(this::onEndTick);
        ClientLifecycleEvents.CLIENT_STOPPING.register(client -> close());
        FabricNavigationCommands.register();
    }

    public static BeyondTheStarsMinecraftClient instance() {
        if (instance == null) {
            throw new IllegalStateException("Minecraft platform is not initialized");
        }
        return instance;
    }

    public NativeMovementModule nativeMovement() {
        if (nativeMovement == null) {
            throw new IllegalStateException("the BeyondTheStars native library is unavailable");
        }
        return nativeMovement;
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

    private void onStartTick(Minecraft client) {
        LocalPlayer player = client.player;
        if (player == null) {
            return;
        }
        ensureInputDecorator(player);
        runtime.tick(frameReader.read(tick++, player));
    }

    private void onEndTick(Minecraft client) {
        if (client.player != null) {
            cameraActuator.apply(client.player);
        }
    }

    private void ensureInputDecorator(LocalPlayer player) {
        if (player.input instanceof PlatformClientInput) {
            return;
        }
        player.input = new PlatformClientInput(player.input, movementActuator);
    }

    private static NativeComponents createNativeComponents() {
        try {
            BeyondTheStars sdk = NativeLibraryBootstrap.load();
            LOGGER.info("Loaded BeyondTheStars native navigation {} from {}", sdk.version(), sdk.nativeLibrary());
            NativeMovementModule movement = new NativeMovementModule(
                    sdk, AgentProfile.defaults(), MovementControllerConfig.defaults(), NativeMovementConfig.defaults());
            return new NativeComponents(sdk, movement, new NativeGroundNavigationModule(sdk, movement));
        } catch (RuntimeException | LinkageError failure) {
            LOGGER.warn("BeyondTheStars native navigation is unavailable; the Fabric hook remains idle", failure);
            return null;
        }
    }

    private void close() {
        if (groundNavigation != null) {
            groundNavigation.close();
            groundNavigation = null;
        }
        if (nativeMovement != null) {
            nativeMovement.close();
            nativeMovement = null;
        }
        restoreVanillaInput(Minecraft.getInstance().player);
        instance = null;
    }

    private record NativeComponents(
            BeyondTheStars sdk, NativeMovementModule movement, NativeGroundNavigationModule ground) {}

    private static void restoreVanillaInput(LocalPlayer player) {
        if (player != null && player.input instanceof PlatformClientInput decorated) {
            ClientInput original = decorated.delegate();
            player.input = original;
        }
    }
}
