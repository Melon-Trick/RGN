package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingConfig;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingMode;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConfig;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryFittingStatus;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;

final class JavaSmoothingStrategyTest {
    private JavaSmoothingStrategyTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var start = new Vec3(2, 2, 2);
        var goal = new Vec3(6, 6, 6);
        try (var volume = sdk.createVolume(VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8)), 1));
                var path = volume.findPath(PathQuery.between(start, goal));
                var controller =
                        sdk.createMovementController(AgentProfile.defaults(), MovementControllerConfig.defaults())) {
            AtomicInteger calls = new AtomicInteger();
            var smoothing = SmoothingConfig.defaults().withStrategy(context -> {
                calls.incrementAndGet();
                check(
                        context.stamp().domain() == NavigationDomains.VOLUME
                                && context.source().size() >= 2,
                        "smoothing context lost domain/points");
                check(context.settings().strategy() == null, "context retained recursive callback");
                return context.source();
            });
            try (var trajectory = volume.createTrajectory(path, TrajectoryConfig.defaults(), smoothing)) {
                check(calls.get() == 1 && trajectory.info().length() > 0, "standalone callback missing");
            }
            controller.setTrajectory(path, volume, TrajectoryConfig.defaults(), smoothing);
            check(calls.get() == 2, "controller callback missing");
            for (int failure = 0; failure < 3; ++failure) {
                final int fault = failure;
                var invalid = smoothing.withStrategy(context -> {
                    if (fault == 0) throw new IllegalStateException("host failure marker");
                    if (fault == 1) return List.of();
                    var points = new ArrayList<>(context.source());
                    points.set(0, Vec3.ZERO);
                    return points;
                });
                try (var ignored = volume.createTrajectory(path, TrajectoryConfig.defaults(), invalid)) {
                    throw new AssertionError("invalid proposal published a trajectory: " + ignored.info());
                } catch (IllegalStateException expected) {
                    check(fault < 2 && expected.getCause() != null, "lost Java callback cause");
                } catch (NativeException expected) {
                    check(fault == 2 && expected.status() == NativeStatus.BUILD_FAILED, "wrong endpoint refusal");
                }
            }
            try (var engine = sdk.createNavigationEngine()) {
                engine.addVolume(volume);
                AtomicBoolean reject = new AtomicBoolean();
                try (var agent = engine.agent(a -> a.flight()
                        .smoothing(s -> s.mode(SmoothingMode.COMFORT).strategy(c -> {
                            calls.incrementAndGet();
                            if (reject.get()) throw new IllegalStateException("agent strategy rejected");
                            return c.source();
                        })))) {
                    // createAgent has already released the submission handle. The engine owns the callback now.
                    int before = calls.get();
                    agent.navigate(start, goal);
                    check(calls.get() > before, "agent lost host strategy after creation");
                    reject.set(true);
                    agent.navigate(goal, start);
                    try (var plan = agent.motionPlan()) {
                        check(
                                plan.diagnostics().fittingStatus() == TrajectoryFittingStatus.CUSTOM_SMOOTHING_FAILED,
                                "agent report concealed the host fitting failure");
                    }
                }
            }
        }
    }

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }
}
