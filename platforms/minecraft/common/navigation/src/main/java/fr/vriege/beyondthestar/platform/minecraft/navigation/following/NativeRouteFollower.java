package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgent;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgentState;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineFrame;
import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionOutcome;
import fr.vriege.beyondthestar.navigation.engine.actions.PendingNavigationAction;
import fr.vriege.beyondthestar.navigation.movement.MovementCommand;
import fr.vriege.beyondthestar.navigation.movement.MovementProgressStatus;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.movement.MovementSupport;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementGuidance;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationBlockageCause;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementGuidanceEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementIntentEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationBlockedEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationCompletedEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationFailureEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.player.PlayerFrameEvent;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementPhysics;
import fr.vriege.beyondthestar.platform.minecraft.navigation.config.RouteFollowerConfig;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;
import fr.vriege.beyondthestar.platform.minecraft.world.coordinate.MinecraftNavigationCoordinates;
import fr.vriege.beyondthestar.platform.minecraft.world.coordinate.NavigationVector;
import java.util.Objects;

/**
 * Game-thread adapter for the persistent Engine agent. Native owns the MotionPlan, look-ahead,
 * progress and action lifecycle. Minecraft applies intents through its ordinary input keys.
 * Planning results transfer exclusive agent ownership here; clear/close cancels and releases it.
 */
public final class NativeRouteFollower implements PlatformModule, AutoCloseable {
    private static final int PRIORITY = 200;
    private final RouteFollowerConfig config;
    private NavigationEngineAgent agent;
    private float maximumSpeed;
    private double landingRadius;
    private double verticalResolution;
    private PlayerFrame previousFrame;
    private boolean stopPending;
    private long routeRequestId;
    private PendingNavigationAction pendingAction;
    private GroundLinkExecution actionExecution;
    private boolean actionAcknowledged;

    public NativeRouteFollower(RouteFollowerConfig config) {
        this.config = Objects.requireNonNull(config, "config");
    }

    /** Takes ownership of a prepared agent; its Engine must remain alive until clear(). */
    public void follow(
            NavigationEngineAgent preparedAgent,
            long requestId,
            float speed,
            double arrivalRadius,
            double rasterHeight) {
        Objects.requireNonNull(preparedAgent, "preparedAgent");
        if (requestId < 0
                || !Float.isFinite(speed)
                || speed <= 0
                || !Double.isFinite(arrivalRadius)
                || arrivalRadius <= 0
                || !Double.isFinite(rasterHeight)
                || rasterHeight <= 0) {
            throw new IllegalArgumentException("invalid host following parameters");
        }
        clear();
        agent = preparedAgent;
        routeRequestId = requestId;
        maximumSpeed = speed;
        landingRadius = arrivalRadius;
        verticalResolution = rasterHeight;
        stopPending = false;
    }

    public void clear() {
        stopPending |= agent != null;
        if (agent != null) {
            agent.close();
            agent = null;
        }
        routeRequestId = 0;
        previousFrame = null;
        resetAction();
    }

    private void resetAction() {
        pendingAction = null;
        actionExecution = null;
        actionAcknowledged = false;
    }

    @Override
    public void install(EventRouter router) {
        router.subscribe(PlayerFrameEvent.class, PRIORITY, this::onFrame);
    }

    private void onFrame(PlayerFrameEvent event, EventPublisher publisher) {
        PlayerFrame frame = event.frame();
        if (agent == null) {
            if (stopPending) {
                publisher.publish(new MovementIntentEvent(event.sequence(), MovementIntent.idle()));
                stopPending = false;
            }
            previousFrame = frame;
            return;
        }
        try {
            NavigationEngineFrame nativeFrame = agent.update(toMovementState(frame), frame.deltaSeconds());
            if (nativeFrame.state() == NavigationEngineAgentState.SUCCEEDED) {
                clear();
                publisher.publish(new MovementIntentEvent(event.sequence(), MovementIntent.idle()));
                publisher.publish(new NavigationCompletedEvent(event.sequence()));
                return;
            }
            if (nativeFrame.state() == NavigationEngineAgentState.FAILED
                    || nativeFrame.state() == NavigationEngineAgentState.CANCELLED) {
                throw new IllegalStateException("native navigation " + nativeFrame.state() + " at segment "
                        + nativeFrame.segmentIndex() + " (" + nativeFrame.pathStatus() + ")");
            }
            MovementCommand command = nativeFrame.movement();
            MovementIntent intent;
            WorldVector executionTarget = point(command.target());
            MovementMode mode = MovementMode.WALK;
            if (nativeFrame.traversingTransition()) {
                if (pendingAction == null) {
                    pendingAction = agent.pendingAction()
                            .orElseThrow(
                                    () -> new IllegalStateException("native traversal has no external action request"));
                    actionExecution = new GroundLinkExecution(
                            pendingAction.traversal(),
                            MovementPhysics.from(frame.movementCapabilities()),
                            landingRadius,
                            verticalResolution);
                }
                GroundLinkExecution.Observation action = actionExecution.observe(frame);
                executionTarget = action.target();
                mode = action.mode();
                if (action.landed() && !actionAcknowledged) {
                    agent.completeAction(pendingAction, NavigationActionOutcome.SUCCEEDED);
                    actionAcknowledged = true;
                }
                // The acknowledgement is consumed by the NEXT update with its fresh host observation.
                intent = actionAcknowledged
                        ? MovementIntent.idle()
                        : new MovementIntent(
                                action.direction(),
                                action.target().subtract(frame.position()).normalized(),
                                1.0F,
                                action.jump(),
                                true,
                                false,
                                true);
            } else {
                resetAction();
                intent = ordinaryIntent(command, frame);
            }
            publisher.publish(new MovementIntentEvent(event.sequence(), intent));
            if (command.valid() || nativeFrame.traversingTransition()) {
                publisher.publish(new MovementGuidanceEvent(
                        event.sequence(),
                        new MovementGuidance(
                                command.valid() ? point(command.target()) : executionTarget,
                                executionTarget,
                                WorldVector.ZERO,
                                0.0,
                                nativeFrame.traversingTransition()
                                        ? pendingAction.traversal().pathPointIndex()
                                        : command.pathPointIndex(),
                                Math.toIntExact(nativeFrame.segmentIndex()),
                                mode,
                                intent.jump(),
                                false,
                                false)));
            }
            if (!nativeFrame.traversingTransition()
                    && nativeFrame.progress().status() == MovementProgressStatus.STALLED) {
                long blockedRequest = routeRequestId;
                clear();
                publisher.publish(new MovementIntentEvent(event.sequence(), MovementIntent.idle()));
                publisher.publish(new NavigationBlockedEvent(
                        event.sequence(),
                        blockedRequest,
                        frame.position(),
                        command.remainingDistance(),
                        command.pathPointIndex(),
                        NavigationBlockageCause.NO_PROGRESS));
            }
        } catch (RuntimeException failure) {
            clear();
            publisher.publish(NavigationFailureEvent.fromThrowable(event.sequence(), "movement-update", failure));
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
        WorldVector forward =
                new WorldVector(-Math.sin(yaw) * Math.cos(pitch), -Math.sin(pitch), Math.cos(yaw) * Math.cos(pitch));
        return new MovementState(
                toVec3(frame.position()),
                toVec3(frame.velocity()),
                toVec3(acceleration),
                toVec3(forward.normalized()),
                new Vec3(0.0F, 0.0F, 1.0F),
                frame.onGround() ? MovementSupport.SUPPORTED : MovementSupport.UNSUPPORTED);
    }

    private MovementIntent ordinaryIntent(MovementCommand command, PlayerFrame frame) {
        if (!command.valid() || command.reachedPathEnd()) {
            return MovementIntent.idle();
        }
        WorldVector direction = point(command.desiredDirection()).normalizedHorizontal();
        // Facing already carries the native trajectory's anticipation and turn-rate policy.
        // The positional target is constrained for steering, not a replacement camera heading.
        WorldVector camera = point(command.desiredForward()).normalized();
        if (camera.equals(WorldVector.ZERO)) {
            camera = point(command.target()).subtract(frame.position()).normalized();
        }
        float speed = MovementActuationPolicy.normalizedSpeed(command.desiredSpeed(), maximumSpeed, 1.0F);
        return new MovementIntent(
                direction,
                camera,
                speed,
                false,
                speed >= config.sprintThreshold(),
                false,
                speed > 0 && !direction.equals(WorldVector.ZERO));
    }

    private static WorldVector point(Vec3 value) {
        return new WorldVector(value.x(), value.z(), value.y());
    }

    private static Vec3 toVec3(WorldVector minecraft) {
        NavigationVector navigation = MinecraftNavigationCoordinates.toNavigation(minecraft);
        return new Vec3((float) navigation.x(), (float) navigation.y(), (float) navigation.z());
    }

    @Override
    public void close() {
        clear();
    }
}
