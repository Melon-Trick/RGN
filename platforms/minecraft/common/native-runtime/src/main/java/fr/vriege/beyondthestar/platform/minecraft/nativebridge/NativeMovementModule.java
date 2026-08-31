package fr.vriege.beyondthestar.platform.minecraft.nativebridge;

import fr.vriege.beyondthestar.AgentProfile;
import fr.vriege.beyondthestar.BeyondTheStars;
import fr.vriege.beyondthestar.MovementCommand;
import fr.vriege.beyondthestar.MovementController;
import fr.vriege.beyondthestar.MovementControllerConfig;
import fr.vriege.beyondthestar.MovementState;
import fr.vriege.beyondthestar.NavigationPath;
import fr.vriege.beyondthestar.NavigationVolume;
import fr.vriege.beyondthestar.TrajectoryConfig;
import fr.vriege.beyondthestar.Vec3;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementGuidance;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementPlanSegment;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementRoutePoint;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationBlockageCause;
import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerMovementCapabilities;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementGuidanceEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementIntentEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationBlockedEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationCompletedEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationFailureEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.PlayerFrameEvent;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementContext;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementExecutionPlan;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementPhysics;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementPrimitiveRegistry;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;
import fr.vriege.beyondthestar.platform.minecraft.world.MinecraftNavigationCoordinates;
import fr.vriege.beyondthestar.platform.minecraft.world.NavigationVector;
import java.util.List;
import java.util.Objects;

public final class NativeMovementModule implements PlatformModule, AutoCloseable {
    private static final int PRIORITY = 200;

    private final MovementController controller;
    private final AgentProfile agent;
    private final NativeMovementConfig config;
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

    public NativeMovementModule(
            BeyondTheStars sdk,
            AgentProfile agent,
            MovementControllerConfig controllerConfig,
            NativeMovementConfig config) {
        this(
                sdk,
                agent,
                controllerConfig,
                config,
                MovementPrimitiveRegistry.vanillaGround(),
                new MovementContext(MovementPhysics.vanillaPlayer()));
    }

    public NativeMovementModule(
            BeyondTheStars sdk,
            AgentProfile agent,
            MovementControllerConfig controllerConfig,
            NativeMovementConfig config,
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
            publisher.publish(new NavigationFailureEvent(event.sequence(), "movement-update", safeMessage(failure)));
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
        float speed;
        boolean jump;
        boolean crouch;
        if (guidance != null) {
            direction = guidance.target().subtract(frame.position()).normalizedHorizontal();
            speed = guidance.evaluation().speedMultiplier();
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
            float maximumSpeed = agent.maximumSpeed();
            speed = maximumSpeed > 0.0F ? Math.clamp(command.desiredSpeed() / maximumSpeed, 0.0F, 1.0F) : 0.0F;
            jump = jumpLatch.update(false, frame.onGround(), frame.deltaSeconds());
            crouch = false;
        }
        boolean active = speed > 0.0F && (!direction.equals(WorldVector.ZERO) || jump || crouch);
        return new MovementIntent(direction, speed, jump, speed >= config.sprintThreshold(), crouch, active);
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

    private static String safeMessage(RuntimeException failure) {
        return failure.getMessage() == null ? failure.getClass().getSimpleName() : failure.getMessage();
    }

    @Override
    public void close() {
        controller.close();
    }
}
