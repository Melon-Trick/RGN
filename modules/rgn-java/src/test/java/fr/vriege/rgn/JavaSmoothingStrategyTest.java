package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.geometry.VoxelCoordinate;
import fr.vriege.rgn.navigation.AgentProfile;
import fr.vriege.rgn.navigation.NavigationDomains;
import fr.vriege.rgn.navigation.movement.MovementControllerConfig;
import fr.vriege.rgn.navigation.query.PathData;
import fr.vriege.rgn.navigation.query.PathQuery;
import fr.vriege.rgn.navigation.trajectory.SmoothingConfig;
import fr.vriege.rgn.navigation.trajectory.SmoothingMode;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConfig;
import fr.vriege.rgn.navigation.trajectory.TrajectoryFittingStatus;
import fr.vriege.rgn.navigation.world.VolumeConfig;
import fr.vriege.rgn.runtime.NativeException;
import fr.vriege.rgn.runtime.NativeStatus;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;

final class JavaSmoothingStrategyTest {
    private JavaSmoothingStrategyTest() {}

    static void run() {
        var sdk = RGN.loadDefault();
        adaptiveCertificates(sdk);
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

    private static PathData.Point point(Vec3 position) {
        return new PathData.Point(position, new VoxelCoordinate(0, 0, 0), 0, Vec3.ZERO, Vec3.ZERO, 0, 0, 0, 0);
    }

    private static void adaptiveCertificates(RGN sdk) {
        int variants = 0;
        var smoothing = new SmoothingConfig(SmoothingMode.CUBIC_HERMITE, 1, 0, 0, 0, 1)
                .withStrategy(context -> context.source());
        for (float scale : new float[] {.25F, 1, 4})
            for (float shift : new float[] {0, 7})
                for (boolean reverse : new boolean[] {false, true})
                    for (boolean repaired : new boolean[] {false, true}) {
                        var points = new ArrayList<>(List.of(
                                point(new Vec3(0, shift, 0)),
                                point(new Vec3(scale, shift + scale, 0)),
                                point(new Vec3(2 * scale, shift, 0))));
                        if (repaired) {
                            points.set(2, point(new Vec3(2 * scale, shift + scale, 0)));
                            points.add(point(new Vec3(3 * scale, shift, 0)));
                        }
                        if (reverse) Collections.reverse(points);
                        var fitting = new TrajectoryConfig(.0625F * scale, 1, 4 * scale, .5F * scale, 64, 1);
                        try (var volume = sdk.createVolume(VolumeConfig.defaults(
                                        new Bounds3(
                                                new Vec3(-scale, shift - scale, -scale),
                                                new Vec3(
                                                        (repaired ? 4 : 3) * scale,
                                                        shift + (repaired ? 1.140625F : 1.125F) * scale,
                                                        scale)),
                                        .125F * scale));
                                var path = sdk.createPath(setup -> setup.points(points));
                                var curve = volume.createTrajectory(path, fitting, smoothing)) {
                            check(curve.info().sampleCount() <= fitting.maximumSamples(), "Java adaptive sample quota");
                            check(
                                    Math.abs(curve.sample(curve.info().length() * .5F)
                                                            .position()
                                                            .y()
                                                    - (shift + (repaired ? 1.0625F : 1.F) * scale))
                                            < .001F * scale,
                                    "Java certificate preserves the selected original or repaired cubic");
                        }
                        ++variants;
                    }
        check(variants == 24, "all Java adaptive certificate variants execute");
    }
}
