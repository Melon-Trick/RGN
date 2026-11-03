package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.NavigationShape;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.AgentProfile;
import fr.vriege.rgn.navigation.NavigationDomains;
import fr.vriege.rgn.navigation.avoidance.AvoidanceAdmission;
import fr.vriege.rgn.navigation.avoidance.AvoidanceForecastAlgorithm;
import fr.vriege.rgn.navigation.avoidance.AvoidanceIntentConfig;
import fr.vriege.rgn.navigation.avoidance.AvoidanceIntentStatus;
import fr.vriege.rgn.navigation.avoidance.AvoidanceMotionIntent;
import fr.vriege.rgn.navigation.movement.MovementControllerConfig;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.navigation.providers.ProviderResult;
import fr.vriege.rgn.navigation.providers.ProviderStatus;
import fr.vriege.rgn.navigation.query.PathPoint;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraint;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.rgn.runtime.ExecutionControl;
import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.UncheckedIOException;
import java.nio.charset.StandardCharsets;
import java.util.List;
import java.util.Objects;

/** Public FFM consumer of the same finite nominal-support corpus as the C ABI. */
final class JavaNominalIntentSupportTest {
    private JavaNominalIntentSupportTest() {}

    private static final float STEP = 1f / 60f;

    private record Case(
            int category,
            int axis,
            float scale,
            int algorithm,
            long bytes,
            long steps,
            float lookahead,
            float lateralVelocity,
            float halfWidth,
            int admission,
            int status,
            long maximumTicks) {
        static Case read(String line) {
            String[] fields = line.split(",");
            require(fields.length == 12, "nominal-support record width");
            return new Case(
                    Integer.parseInt(fields[0]),
                    Integer.parseInt(fields[1]),
                    Float.parseFloat(fields[2]),
                    Integer.parseInt(fields[3]),
                    Long.parseLong(fields[4]),
                    Long.parseLong(fields[5]),
                    Float.parseFloat(fields[6]),
                    Float.parseFloat(fields[7]),
                    Float.parseFloat(fields[8]),
                    Integer.parseInt(fields[9]),
                    Integer.parseInt(fields[10]),
                    Long.parseLong(fields[11]));
        }

        Vec3 vector(float forward, float side, float up) {
            return switch (axis) {
                case 0 -> new Vec3(forward, side, up);
                case 1 -> new Vec3(up, forward, side);
                case 2 -> new Vec3(side, up, forward);
                default -> throw new IllegalArgumentException("corpus axis");
            };
        }

        float side(Vec3 point) {
            return switch (axis) {
                case 0 -> point.y();
                case 1 -> point.z();
                case 2 -> point.x();
                default -> throw new IllegalArgumentException("corpus axis");
            };
        }

        AgentProfile profile() {
            return new AgentProfile(
                    List.of(NavigationDomains.VOLUME),
                    List.of(),
                    .2f * scale,
                    .4f * scale,
                    2 * scale,
                    8 * scale,
                    8 * scale,
                    64 * scale,
                    3,
                    false);
        }

        MovementControllerConfig movement() {
            MovementControllerConfig defaults = MovementControllerConfig.defaults();
            return new MovementControllerConfig(
                    defaults.waypointTolerance() * scale,
                    lookahead,
                    defaults.slowdownDistance() * scale,
                    defaults.minimumProgressDistance() * scale,
                    defaults.stallTimeoutSeconds(),
                    defaults.maximumProgressSampleSeconds(),
                    defaults.motionPlan(),
                    defaults.maximumPredictionSteps(),
                    defaults.arrivalTolerance() * scale,
                    defaults.predictionMode());
        }
    }

    private static final class Band implements TrajectoryConstraint {
        private final Case row;

        Band(Case row) {
            this.row = row;
        }

        @Override
        public TrajectoryConstraintStamp stamp() {
            return new TrajectoryConstraintStamp(NavigationDomains.VOLUME, 91, 1);
        }

        @Override
        public boolean contains(Vec3 point) {
            return Math.abs(row.side(point)) <= row.halfWidth();
        }

        @Override
        public boolean permitsSegment(Vec3 from, Vec3 to, float radius) {
            // The slab is convex: both endpoint spheres inside its two planes
            // certify the whole swept sphere, with no sampling or tolerance.
            return radius >= 0
                    && Float.isFinite(radius)
                    && Math.abs(row.side(from)) + radius <= row.halfWidth()
                    && Math.abs(row.side(to)) + radius <= row.halfWidth();
        }
    }

    private static void runCase(RGN sdk, Case row) {
        AgentProfile profile = row.profile();
        Band band = new Band(row);
        MovementState observed = new MovementState(
                Vec3.ZERO,
                row.vector(row.scale(), row.lateralVelocity(), 0),
                Vec3.ZERO,
                row.vector(1, 0, 0),
                row.vector(0, 0, 1));
        try (var controller = sdk.createMovementController(profile, row.movement());
                var system = sdk.createOrcaAvoidance(c -> c.timeStep(STEP));
                var cancellation = sdk.cancellationToken()) {
            // Public provider capture owns the oracle after all source handles close.
            // This fixture supplies only a straight route and a convex support oracle;
            // Java never computes tracking, physical responses or admission decisions.
            try (var provider = sdk.provider(p -> p.domain(NavigationDomains.VOLUME)
                            .bounds(new Bounds3(
                                    new Vec3(-10 * row.scale(), -10 * row.scale(), -10 * row.scale()),
                                    new Vec3(10 * row.scale(), 10 * row.scale(), 10 * row.scale())))
                            .revision(() -> 1)
                            .strategy(request -> new ProviderResult(
                                    ProviderStatus.SUCCESS,
                                    List.of(
                                            new PathPoint(
                                                    request.query().start(),
                                                    row.vector(1, 0, 0),
                                                    row.vector(1, 0, 0),
                                                    row.halfWidth(),
                                                    profile.maximumSpeed()),
                                            new PathPoint(
                                                    request.query().goal(),
                                                    row.vector(1, 0, 0),
                                                    row.vector(1, 0, 0),
                                                    row.halfWidth(),
                                                    profile.maximumSpeed())),
                                    3 * row.scale(),
                                    0,
                                    0,
                                    row.halfWidth()))
                            .constraint(path -> band));
                    var engine = sdk.createNavigationEngine()) {
                engine.addProvider(provider);
                try (var routed = engine.createAgent(profile, row.movement())) {
                    routed.navigate(Vec3.ZERO, row.vector(3 * row.scale(), 0, 0));
                    try (var plan = routed.motionPlan()) {
                        controller.setMotionPlan(plan);
                    }
                }
            }
            long agent = system.addAgent(
                    Vec3.ZERO,
                    c -> c.maximumSpeed(profile.maximumSpeed()).shape(NavigationShape.sphere(profile.radius())));
            system.observeMotion(agent, profile, observed, c -> {});
            if (row.category() == 4) cancellation.cancel();
            AvoidanceIntentConfig config = AvoidanceIntentConfig.configured(
                    c -> c.forecast(AvoidanceForecastAlgorithm.values()[row.algorithm()])
                            .memory(row.bytes())
                            .steps(row.steps())
                            .control(ExecutionControl.defaults().cancellation(cancellation)));
            boolean arrived = false;
            long maximumTicks = row.category() < 2 ? row.maximumTicks() : 1;
            for (long tick = 0; tick < maximumTicks; tick++) {
                var command = controller.update(observed, STEP);
                require(command.valid(), "current nominal step is executable");
                system.setPreferredVelocity(agent, command.desiredVelocity());
                var result = system.stepWithIntents(List.of(new AvoidanceMotionIntent(agent, controller, 1)), config);
                if (tick == 0)
                    require(
                            result.admission() == AvoidanceAdmission.fromNative(row.admission())
                                    && result.status() == AvoidanceIntentStatus.fromNative(row.status()),
                            "nominal-support " + row + " -> " + result);
                else
                    require(
                            result.applied()
                                    && (result.status() == AvoidanceIntentStatus.SUCCESS
                                            || result.status() == AvoidanceIntentStatus.NOT_REQUESTED),
                            "positive journey has no hidden forecast refusal or retry");
                require(
                        result.forecastSteps() <= row.steps() && result.retainedBytes() <= row.bytes(),
                        "public work/memory bounds are preserved");
                MovementState after = system.motionState(agent);
                if (!result.applied())
                    require(after.equals(observed), "refused transaction preserves the complete state");
                else
                    require(
                            band.permitsSegment(observed.position(), after.position(), profile.radius()),
                            "the published step remains inside the retained support");
                System.out.println("java_nominal_support=" + row.category() + "," + row.axis() + "," + row.scale()
                        + "," + row.algorithm() + "," + tick + "," + result.admission() + "," + result.status()
                        + "," + result.forecastSteps() + "," + result.retainedBytes() + "," + vector(after.position())
                        + "," + vector(after.velocity()) + "," + vector(after.acceleration()) + ","
                        + vector(after.forward())
                        + "," + vector(after.up()) + "," + after.support().nativeValue());
                observed = after;
                if (command.reachedPathEnd()
                        && after.velocity().equals(Vec3.ZERO)
                        && after.acceleration().equals(Vec3.ZERO)) {
                    arrived = true;
                    break;
                }
            }
            require(row.category() >= 2 || arrived, "public journey reaches observed terminal rest");
        }
    }

    private static String vector(Vec3 value) {
        return value.x() + "," + value.y() + "," + value.z();
    }

    static void run(RGN sdk) {
        int cases = 0;
        try (var input = new BufferedReader(new InputStreamReader(
                Objects.requireNonNull(
                        JavaNominalIntentSupportTest.class.getResourceAsStream("/nominal-intent-support.csv")),
                StandardCharsets.UTF_8))) {
            require(input.readLine() != null, "nominal-support header");
            for (String line; (line = input.readLine()) != null; ) {
                if (!line.isBlank()) {
                    runCase(sdk, Case.read(line));
                    cases++;
                }
            }
        } catch (IOException failure) {
            throw new UncheckedIOException(failure);
        }
        require(cases == 90, "five categories, three axes/scales, both forecast strategies");
        System.out.println("java_nominal_support_cases=" + cases);
    }

    public static void main(String[] args) {
        run(RGN.loadDefault());
    }

    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
