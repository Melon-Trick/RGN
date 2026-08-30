package fr.vriege.beyondthestar;

import java.time.Duration;

/** Dependency-free end-to-end contract test executed against the real shared library. */
public final class JavaBindingSmokeTest {
    private JavaBindingSmokeTest() {}

    public static void main(String[] arguments) {
        BeyondTheStars sdk = BeyondTheStars.loadDefault();
        require(sdk.version().abiMajor() == 1, "unexpected ABI major");
        require(sdk.version().abiMinor() >= 2, "ABI 1.2 or newer is required");
        require(
            sdk.version().capabilities().contains(NativeVersion.Capability.ASYNC_QUERIES),
            "asynchronous queries must be available");

        Bounds3 bounds = new Bounds3(Vec3.ZERO, new Vec3(4.0F, 4.0F, 4.0F));
        PathQuery request = PathQuery
            .between(new Vec3(0.5F, 0.5F, 0.5F), new Vec3(3.5F, 3.5F, 3.5F))
            .withClearance(0.25F, 0.1F)
            .withSmoothing(2);

        try (NavigationVolume volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1.0F));
             NavigationPath path = volume.findPath(request);
             NavigationTrajectory trajectory = volume.createTrajectory(
                 path, TrajectoryConfig.defaults());
             MovementController controller = sdk.createMovementController(
                 AgentProfile.defaults(), MovementControllerConfig.defaults());
             NavigationWorld world = sdk.createWorld()) {
            require(volume.id() != 0L, "volume id must be allocated");
            volume.setOccupied(0, 3, 0, true);
            volume.setOccupied(0, 3, 0, false);
            require(path.pointCount() >= 2L, "path must contain at least two points");
            require(path.points().size() == path.pointCount(), "point list must be complete");
            require(path.info().length() > 0.0F, "path length must be positive");

            TrajectoryInfo trajectoryInfo = trajectory.info();
            require(trajectoryInfo.length() > 0.0F, "trajectory length must be positive");
            TrajectorySample midpoint = trajectory.sample(trajectoryInfo.length() * 0.5F);
            require(midpoint.normalizedDistance() > 0.0F, "trajectory midpoint must advance");

            controller.setPath(path);
            MovementCommand command = controller.update(
                MovementState.stationaryAt(request.start()), 0.1F);
            require(command.valid(), "movement command must be valid");
            require(command.desiredSpeed() >= 0.0F, "desired speed cannot be negative");
            controller.clear();
            controller.setTrajectory(path, volume, TrajectoryConfig.defaults());
            require(
                controller.update(MovementState.stationaryAt(request.start()), 0.1F).valid(),
                "trajectory movement command must be valid");

            world.addVolume(volume);
            try (NavigationSnapshot snapshot = world.captureSnapshot();
                 NavigationPath snapshotPath = snapshot.findPath(request);
                 NavigationScheduler scheduler = sdk.createScheduler(new SchedulerConfig(1, 16));
                 NavigationQuery query = scheduler.submit(
                     snapshot,
                     new AsyncPathQuery(
                         request, 10, Duration.ofSeconds(1), Duration.ofSeconds(1)))) {
                world.removeVolume(volume.id());
                require(snapshot.info().volumeCount() == 1L, "snapshot must contain one volume");
                require(snapshotPath.pointCount() >= 2L, "snapshot path must be usable");
                require(query.id() != 0L, "query id must be allocated");
                require(query.await(Duration.ofSeconds(2)), "query did not complete in time");
                require(query.state() == QueryState.SUCCEEDED, "query must succeed");
                try (NavigationPath asynchronousPath = query.result()) {
                    require(asynchronousPath.pointCount() >= 2L, "asynchronous path must be usable");
                }
                SchedulerStats stats = scheduler.stats();
                require(stats.submitted() == 1L, "scheduler submission counter must advance");
                require(stats.completed() == 1L, "scheduler completion counter must advance");
            }
        }

        NavigationVolume closed = sdk.createVolume(VolumeConfig.defaults(bounds, 1.0F));
        closed.close();
        closed.close();
        try {
            closed.id();
            throw new AssertionError("closed handles must reject use");
        } catch (IllegalStateException expected) {
            // Expected: close is idempotent, while subsequent native access is rejected.
        }

        System.out.println("BeyondTheStars Java binding smoke test passed: " + sdk.version());
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
