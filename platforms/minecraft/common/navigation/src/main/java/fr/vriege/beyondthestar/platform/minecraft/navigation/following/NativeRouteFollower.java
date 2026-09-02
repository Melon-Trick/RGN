package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

import fr.vriege.beyondthestar.BeyondTheStars;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.movement.MovementCommand;
import fr.vriege.beyondthestar.navigation.movement.MovementController;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConfig;
import fr.vriege.beyondthestar.navigation.world.NavigationVolume;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementGuidance;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementPlanSegment;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementRoutePoint;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.PlayerMovementCapabilities;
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
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementContext;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementExecutionPlan;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementPhysics;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementPrimitiveRegistry;
import fr.vriege.beyondthestar.platform.minecraft.navigation.config.RouteFollowerConfig;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;
import fr.vriege.beyondthestar.platform.minecraft.world.coordinate.MinecraftNavigationCoordinates;
import fr.vriege.beyondthestar.platform.minecraft.world.coordinate.NavigationVector;
import java.util.List;
import java.util.Objects;

public final class NativeRouteFollower implements PlatformModule, AutoCloseable {
    private static final int PRIORITY = 200;

    private final MovementController controller;
    private final AgentProfile agent;
    private final RouteFollowerConfig config;
    private final MovementProgressMonitor progress;
    private final CorridorDeviationMonitor corridorDeviation;
    private final MovementPrimitiveRegistry primitiveRegistry;
    private final MovementContext movementContext;
    private final JumpCommandLatch jumpLatch = new JumpCommandLatch();
    private PlayerFrame previousFrame;
    private MovementExecutionPlan executionPlan;
    private boolean routeAssigned;
    private boolean stopPending;
    private long routeRequestId;

    public NativeRouteFollower(
            BeyondTheStars sdk,
            AgentProfile agent,
            MovementControllerConfig controllerConfig,
            RouteFollowerConfig config) {
        this(
                sdk,
                agent,
                controllerConfig,
                config,
                MovementPrimitiveRegistry.vanillaGround(),
                new MovementContext(MovementPhysics.vanillaPlayer()));
    }

    public NativeRouteFollower(
            BeyondTheStars sdk,
            AgentProfile agent,
            MovementControllerConfig controllerConfig,
            RouteFollowerConfig config,
            MovementPrimitiveRegistry primitiveRegistry,
            MovementContext movementContext) {
        Objects.requireNonNull(sdk, "sdk");
        this.agent = Objects.requireNonNull(agent, "agent");
        this.config = Objects.requireNonNull(config, "config");
        this.primitiveRegistry = Objects.requireNonNull(primitiveRegistry, "primitiveRegistry");
        this.movementContext = Objects.requireNonNull(movementContext, "movementContext");
        progress = new MovementProgressMonitor(config.minimumProgressDistance(), config.stuckTimeoutSeconds());
        corridorDeviation = new CorridorDeviationMonitor(config.corridorExitTimeoutSeconds());
        controller = sdk.createMovementController(agent, Objects.requireNonNull(controllerConfig, "controllerConfig"));
    }

    public void setPath(NavigationPath path) {
        setPath(path, 0L);
    }

    public void setPath(NavigationPath path, long requestId) {
        if (requestId < 0L) {
            throw new IllegalArgumentException("requestId must not be negative");
        }
        controller.setPath(path);
        executionPlan = null;
        routeRequestId = requestId;
        routeAssigned = true;
        stopPending = false;
        progress.reset();
        corridorDeviation.reset();
        jumpLatch.reset();
    }

    public List<MovementPlanSegment> setPath(NavigationPath path, long requestId, List<MovementRoutePoint> route) {
        return setPath(path, requestId, route, movementContext.physics());
    }

    public List<MovementPlanSegment> setPath(
            NavigationPath path,
            long requestId,
            List<MovementRoutePoint> route,
            PlayerMovementCapabilities capabilities) {
        Objects.requireNonNull(capabilities, "capabilities");
        return setPath(path, requestId, route, MovementPhysics.from(capabilities));
    }

    private List<MovementPlanSegment> setPath(
            NavigationPath path, long requestId, List<MovementRoutePoint> route, MovementPhysics physics) {
        if (requestId < 0L) {
            throw new IllegalArgumentException("requestId must not be negative");
        }
        if (route.size() < 2) {
            setPath(path, requestId);
            return List.of();
        }
        MovementExecutionPlan compiled =
                MovementExecutionPlan.compileRoute(route, primitiveRegistry, new MovementContext(physics));
        controller.setPath(path);
        executionPlan = compiled;
        routeRequestId = requestId;
        routeAssigned = true;
        stopPending = false;
        progress.reset();
        corridorDeviation.reset();
        jumpLatch.reset();
        return compiled.segments();
    }

    public void setTrajectory(NavigationPath path, NavigationVolume volume, TrajectoryConfig trajectoryConfig) {
        controller.setTrajectory(path, volume, trajectoryConfig);
        executionPlan = null;
        routeRequestId = 0L;
        routeAssigned = true;
        stopPending = false;
        progress.reset();
        corridorDeviation.reset();
        jumpLatch.reset();
    }

    public void clear() {
        stopPending = routeAssigned;
        controller.clear();
        executionPlan = null;
        routeAssigned = false;
        routeRequestId = 0L;
        previousFrame = null;
        progress.reset();
        corridorDeviation.reset();
        jumpLatch.reset();
    }

    @Override
    public void install(EventRouter router) {
        router.subscribe(PlayerFrameEvent.class, PRIORITY, this::onFrame);
    }

    private void onFrame(PlayerFrameEvent event, EventPublisher publisher) {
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
            MovementExecutionPlan.Guidance guidance =
                    command.valid() && !command.reachedPathEnd() && executionPlan != null
                            ? executionPlan.guide(frame.position(), command.pathPointIndex())
                            : null;
            MovementIntent intent = command.valid() && !command.reachedPathEnd()
                    ? toIntent(command, frame, guidance)
                    : MovementIntent.idle();
            publisher.publish(new MovementIntentEvent(event.sequence(), intent));
            if (guidance != null) {
                publisher.publish(new MovementGuidanceEvent(event.sequence(), toGuidance(command, guidance)));
            }
            if (command.reachedPathEnd()) {
                controller.clear();
                executionPlan = null;
                routeAssigned = false;
                routeRequestId = 0L;
                progress.reset();
                corridorDeviation.reset();
                jumpLatch.reset();
                publisher.publish(new NavigationCompletedEvent(event.sequence()));
            } else {
                boolean leftCorridor = guidance != null
                        && corridorDeviation.observe(guidance.corridorExceeded(), frame.deltaSeconds());
                boolean stoppedProgress = command.valid()
                        && intent.active()
                        && progress.observe(
                                command.remainingDistance(), command.pathPointIndex(), frame.deltaSeconds());
                if (leftCorridor || stoppedProgress) {
                    block(
                            event,
                            publisher,
                            frame,
                            command,
                            leftCorridor ? NavigationBlockageCause.LEFT_CORRIDOR : NavigationBlockageCause.NO_PROGRESS);
                }
            }
        } catch (RuntimeException failure) {
            controller.clear();
            executionPlan = null;
            routeAssigned = false;
            routeRequestId = 0L;
            progress.reset();
            corridorDeviation.reset();
            jumpLatch.reset();
            publisher.publish(NavigationFailureEvent.fromThrowable(event.sequence(), "movement-update", failure));
            publisher.publish(new MovementIntentEvent(event.sequence(), MovementIntent.idle()));
        } finally {
            previousFrame = frame;
        }
    }

    private void block(
            PlayerFrameEvent event,
            EventPublisher publisher,
            PlayerFrame frame,
            MovementCommand command,
            NavigationBlockageCause cause) {
        controller.clear();
        executionPlan = null;
        routeAssigned = false;
        long blockedRequestId = routeRequestId;
        routeRequestId = 0L;
        publisher.publish(new MovementIntentEvent(event.sequence(), MovementIntent.idle()));
        publisher.publish(new NavigationBlockedEvent(
                event.sequence(),
                blockedRequestId,
                frame.position(),
                command.remainingDistance(),
                command.pathPointIndex(),
                cause));
        progress.reset();
        corridorDeviation.reset();
        jumpLatch.reset();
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
                new Vec3(0.0F, 0.0F, 1.0F));
    }

    private MovementIntent toIntent(
            MovementCommand command, PlayerFrame frame, MovementExecutionPlan.Guidance guidance) {
        WorldVector direction;
        float maximumSpeed = agent.maximumSpeed();
        float primitiveMultiplier =
                guidance == null ? 1.0F : guidance.evaluation().speedMultiplier();
        float speed =
                MovementActuationPolicy.normalizedSpeed(command.desiredSpeed(), maximumSpeed, primitiveMultiplier);
        boolean jump;
        boolean crouch;
        if (guidance != null) {
            direction = guidance.target().subtract(frame.position()).normalizedHorizontal();
            boolean jumpRequested = MovementActuationPolicy.requestsJump(
                    guidance.evaluation(), frame.onGround(), frame.horizontalCollision());
            jump = jumpLatch.update(jumpRequested, frame.onGround(), frame.deltaSeconds());
            crouch = guidance.evaluation().crouch();
        } else {
            NavigationVector navigationDirection = new NavigationVector(
                    command.desiredDirection().x(),
                    command.desiredDirection().y(),
                    command.desiredDirection().z());
            direction = MinecraftNavigationCoordinates.toMinecraft(navigationDirection)
                    .normalizedHorizontal();
            jump = jumpLatch.update(false, frame.onGround(), frame.deltaSeconds());
            crouch = false;
        }
        WorldVector cameraDirection = cameraDirection(command, frame, guidance);
        boolean active = speed > 0.0F && (!direction.equals(WorldVector.ZERO) || jump || crouch);
        return new MovementIntent(
                direction, cameraDirection, speed, jump, speed >= config.sprintThreshold(), crouch, active);
    }

    private static WorldVector cameraDirection(
            MovementCommand command, PlayerFrame frame, MovementExecutionPlan.Guidance guidance) {
        WorldVector lookAheadTarget = MinecraftNavigationCoordinates.toMinecraft(new NavigationVector(
                command.target().x(), command.target().y(), command.target().z()));
        WorldVector towardLookAhead = lookAheadTarget.subtract(frame.position()).normalized();
        if (!towardLookAhead.equals(WorldVector.ZERO)) {
            return towardLookAhead;
        }
        if (guidance != null) {
            WorldVector towardExecutionTarget =
                    guidance.target().subtract(frame.position()).normalized();
            if (!towardExecutionTarget.equals(WorldVector.ZERO)) {
                return towardExecutionTarget;
            }
        }
        NavigationVector navigationFacing = new NavigationVector(
                command.desiredForward().x(),
                command.desiredForward().y(),
                command.desiredForward().z());
        return MinecraftNavigationCoordinates.toMinecraft(navigationFacing).normalized();
    }

    private static MovementGuidance toGuidance(MovementCommand command, MovementExecutionPlan.Guidance guidance) {
        NavigationVector target = new NavigationVector(
                command.target().x(), command.target().y(), command.target().z());
        return new MovementGuidance(
                MinecraftNavigationCoordinates.toMinecraft(target),
                guidance.target(),
                guidance.projection(),
                guidance.crossTrackError(),
                command.pathPointIndex(),
                guidance.segmentIndex(),
                guidance.evaluation().mode(),
                guidance.evaluation().jump(),
                guidance.corridorExceeded());
    }

    private static Vec3 toVec3(WorldVector minecraft) {
        NavigationVector navigation = MinecraftNavigationCoordinates.toNavigation(minecraft);
        return new Vec3((float) navigation.x(), (float) navigation.y(), (float) navigation.z());
    }

    @Override
    public void close() {
        controller.close();
    }
}
