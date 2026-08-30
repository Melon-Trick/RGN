package fr.vriege.beyondthestar.platform.minecraft.fabric;

import fr.vriege.beyondthestar.AgentProfile;
import fr.vriege.beyondthestar.BeyondTheStars;
import fr.vriege.beyondthestar.MovementControllerConfig;
import fr.vriege.beyondthestar.platform.minecraft.camera.CameraControlModule;
import fr.vriege.beyondthestar.platform.minecraft.camera.CameraFollowConfig;
import fr.vriege.beyondthestar.platform.minecraft.movement.MovementControlModule;
import fr.vriege.beyondthestar.platform.minecraft.nativebridge.NativeLibraryBootstrap;
import fr.vriege.beyondthestar.platform.minecraft.nativebridge.NativeMovementConfig;
import fr.vriege.beyondthestar.platform.minecraft.nativebridge.NativeMovementModule;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformRuntime;
import net.fabricmc.api.ClientModInitializer;
import net.fabricmc.fabric.api.client.event.lifecycle.v1.ClientLifecycleEvents;
import net.fabricmc.fabric.api.client.event.lifecycle.v1.ClientTickEvents;
import net.minecraft.client.Minecraft;
import net.minecraft.client.player.ClientInput;
import net.minecraft.client.player.LocalPlayer;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;

/** Fabric composition root; all navigation policy remains in engine-neutral modules. */
public final class BeyondTheStarsMinecraftClient implements ClientModInitializer {
    private static final Logger LOGGER =
        LoggerFactory.getLogger(BeyondTheStarsMinecraftClient.class);
    private static BeyondTheStarsMinecraftClient instance;

    private final FabricMovementActuator movementActuator = new FabricMovementActuator();
    private final FabricCameraActuator cameraActuator = new FabricCameraActuator();
    private final FabricPlayerFrameReader frameReader = new FabricPlayerFrameReader();
    private PlatformRuntime runtime;
    private NativeMovementModule nativeMovement;
    private long tick;

    @Override
    public void onInitializeClient() {
        if (instance != null) {
            throw new IllegalStateException("Minecraft platform was initialized twice");
        }
        instance = this;
        nativeMovement = createNativeMovement();
        PlatformRuntime.Builder builder = PlatformRuntime.builder()
            .install(new MovementControlModule())
            .install(new CameraControlModule(CameraFollowConfig.defaults()))
            .install(movementActuator)
            .install(cameraActuator);
        if (nativeMovement != null) {
            builder.install(nativeMovement);
        }
        runtime = builder.build();

        ClientTickEvents.START_CLIENT_TICK.register(this::onStartTick);
        ClientTickEvents.END_CLIENT_TICK.register(this::onEndTick);
        ClientLifecycleEvents.CLIENT_STOPPING.register(client -> close());
    }

    /** Returns the initialized Fabric platform composition root. */
    public static BeyondTheStarsMinecraftClient instance() {
        if (instance == null) {
            throw new IllegalStateException("Minecraft platform is not initialized");
        }
        return instance;
    }

    /** Returns the native route follower used by integrations that submit paths. */
    public NativeMovementModule nativeMovement() {
        if (nativeMovement == null) {
            throw new IllegalStateException("the BeyondTheStars native library is unavailable");
        }
        return nativeMovement;
    }

    /** Returns the event-first runtime for application-defined observers and intents. */
    public PlatformRuntime runtime() {
        return runtime;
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

    private static NativeMovementModule createNativeMovement() {
        try {
            BeyondTheStars sdk = NativeLibraryBootstrap.load();
            LOGGER.info("Loaded BeyondTheStars native navigation {} from {}",
                sdk.version(), sdk.nativeLibrary());
            return new NativeMovementModule(
                sdk,
                AgentProfile.defaults(),
                MovementControllerConfig.defaults(),
                NativeMovementConfig.defaults());
        } catch (RuntimeException | LinkageError failure) {
            LOGGER.warn(
                "BeyondTheStars native navigation is unavailable; the Fabric hook remains idle",
                failure);
            return null;
        }
    }

    private void close() {
        if (nativeMovement != null) {
            nativeMovement.close();
            nativeMovement = null;
        }
        restoreVanillaInput(Minecraft.getInstance().player);
        instance = null;
    }

    private static void restoreVanillaInput(LocalPlayer player) {
        if (player != null && player.input instanceof PlatformClientInput decorated) {
            ClientInput original = decorated.delegate();
            player.input = original;
        }
    }
}
