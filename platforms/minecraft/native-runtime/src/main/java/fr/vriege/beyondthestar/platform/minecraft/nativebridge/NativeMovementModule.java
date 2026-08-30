package fr.vriege.beyondthestar.platform.minecraft.nativebridge;

import fr.vriege.beyondthestar.AgentProfile;
import fr.vriege.beyondthestar.BeyondTheStars;
import fr.vriege.beyondthestar.MovementCommand;
import fr.vriege.beyondthestar.MovementController;
import fr.vriege.beyondthestar.MovementControllerConfig;
import fr.vriege.beyondthestar.MovementState;
import fr.vriege.beyondthestar.NavigationPath;
import fr.vriege.beyondthestar.NavigationVolume;
import fr.vriege.beyondthestar.NativeException;
import fr.vriege.beyondthestar.TrajectoryConfig;
import fr.vriege.beyondthestar.Vec3;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementIntentEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationFailureEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationCompletedEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.PlayerFrameEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;
import fr.vriege.beyondthestar.platform.minecraft.world.MinecraftNavigationCoordinates;
import fr.vriege.beyondthestar.platform.minecraft.world.NavigationVector;
import java.util.Objects;

public final class NativeMovementModule implements PlatformModule, AutoCloseable {
    private static final int PRIORITY = 200;

    private final MovementController controller;
    private final AgentProfile agent;
    private final NativeMovementConfig config;
    private PlayerFrame previousFrame;
    private boolean routeAssigned;
    private boolean stopPending;

    public NativeMovementModule(
        BeyondTheStars sdk,
        AgentProfile agent,
        MovementControllerConfig controllerConfig,
        NativeMovementConfig config
    ) {
        Objects.requireNonNull(sdk, "sdk");
        this.agent = Objects.requireNonNull(agent, "agent");
        this.config = Objects.requireNonNull(config, "config");
        controller = sdk.createMovementController(
            agent, Objects.requireNonNull(controllerConfig, "controllerConfig"));
    }

    public void setPath(NavigationPath path) {
        controller.setPath(path);
        routeAssigned = true;
        stopPending = false;
    }

    public void setTrajectory(
        NavigationPath path,
        NavigationVolume volume,
        TrajectoryConfig trajectoryConfig
    ) {
        controller.setTrajectory(path, volume, trajectoryConfig);
        routeAssigned = true;
        stopPending = false;
    }

    public void clear() {
        stopPending = routeAssigned;
        controller.clear();
        routeAssigned = false;
        previousFrame = null;
    }

    @Override
    public void install(EventRouter router) {
        router.subscribe(PlayerFrameEvent.class, PRIORITY, this::onFrame);
    }

    private void onFrame(PlayerFrameEvent event, fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher publisher) {
        PlayerFrame frame = event.frame();
        if (!routeAssigned) {
            if (stopPending) {
                publisher.publish(new MovementIntentEvent(event.sequence(), MovementIntent.idle()));
                stopPending = false;
            }
            previousFrame = frame;
            return;
        }

        try {
            MovementCommand command = controller.update(toMovementState(frame), frame.deltaSeconds());
            MovementIntent intent = command.valid() && !command.reachedPathEnd()
                ? toIntent(command, frame)
                : MovementIntent.idle();
            publisher.publish(new MovementIntentEvent(event.sequence(), intent));
            if (command.reachedPathEnd()) {
                controller.clear();
                routeAssigned = false;
                publisher.publish(new NavigationCompletedEvent(event.sequence()));
            }
        } catch (NativeException failure) {
            routeAssigned = false;
            publisher.publish(new NavigationFailureEvent(
                event.sequence(), "movement-update", safeMessage(failure)));
            publisher.publish(new MovementIntentEvent(event.sequence(), MovementIntent.idle()));
        } finally {
            previousFrame = frame;
        }
    }

    private MovementState toMovementState(PlayerFrame frame) {
        WorldVector acceleration = previousFrame == null
            ? WorldVector.ZERO
            : frame.velocity().subtract(previousFrame.velocity()).multiply(1.0 / frame.deltaSeconds());
        double yaw = Math.toRadians(frame.yawDegrees());
        double pitch = Math.toRadians(frame.pitchDegrees());
        WorldVector forward = new WorldVector(
            -Math.sin(yaw) * Math.cos(pitch),
            -Math.sin(pitch),
            Math.cos(yaw) * Math.cos(pitch));
        return new MovementState(
            toVec3(frame.position()),
            toVec3(frame.velocity()),
            toVec3(acceleration),
            toVec3(forward.normalized()),
            new Vec3(0.0F, 0.0F, 1.0F));
    }

    private MovementIntent toIntent(MovementCommand command, PlayerFrame frame) {
        NavigationVector navigationDirection = new NavigationVector(
            command.desiredDirection().x(),
            command.desiredDirection().y(),
            command.desiredDirection().z());
        WorldVector direction = MinecraftNavigationCoordinates
            .toMinecraft(navigationDirection)
            .normalizedHorizontal();
        float maximumSpeed = agent.maximumSpeed();
        float speed = maximumSpeed > 0.0F
            ? Math.clamp(command.desiredSpeed() / maximumSpeed, 0.0F, 1.0F)
            : 0.0F;
        boolean ascending = command.desiredDirection().z() > 0.15F
            || command.target().z() > toVec3(frame.position()).z() + 0.45F;
        boolean jump = frame.onGround() && speed > 0.0F
            && (ascending || frame.horizontalCollision());
        return new MovementIntent(
            direction, speed, jump, speed >= config.sprintThreshold(), false, speed > 0.0F);
    }

    private static Vec3 toVec3(WorldVector minecraft) {
        NavigationVector navigation = MinecraftNavigationCoordinates.toNavigation(minecraft);
        return new Vec3((float) navigation.x(), (float) navigation.y(), (float) navigation.z());
    }

    private static String safeMessage(NativeException failure) {
        return failure.getMessage() == null ? failure.getClass().getSimpleName() : failure.getMessage();
    }

    @Override
    public void close() {
        controller.close();
    }
}
