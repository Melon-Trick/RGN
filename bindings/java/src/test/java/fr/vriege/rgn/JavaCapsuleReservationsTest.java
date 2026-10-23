package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.TriangleMesh;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.coordination.ReservationCatalogResult;
import fr.vriege.rgn.navigation.coordination.ReservationCbsBudgetMode;
import fr.vriege.rgn.navigation.coordination.ReservationCbsSearchAlgorithm;
import fr.vriege.rgn.navigation.coordination.ReservationExecution;
import fr.vriege.rgn.navigation.coordination.ReservationRouteAlgorithm;
import fr.vriege.rgn.navigation.coordination.Reservations;
import fr.vriege.rgn.navigation.engine.NavigationEngine;
import fr.vriege.rgn.navigation.engine.NavigationEngineAgent;
import fr.vriege.rgn.navigation.engine.NavigationEngineAgentState;
import fr.vriege.rgn.navigation.engine.NavigationReservationObservation;
import fr.vriege.rgn.navigation.ground.GroundNavigationConfig;
import fr.vriege.rgn.navigation.movement.MovementControllerConfig;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.navigation.query.PathResultStatus;
import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.UncheckedIOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/** Same CSV as the native and pure C consumers; all planning remains native. */
final class JavaCapsuleReservationsTest {
    private JavaCapsuleReservationsTest() {}

    private record Fixture(
            int id,
            float height,
            float speed,
            float acceleration,
            float deceleration,
            float jerk,
            boolean quarterTurn,
            boolean reverse,
            int delaySteps) {
        static Fixture parse(String line) {
            var fields = line.split(",");
            check(fields.length == 9, "complete capsule fixture row");
            return new Fixture(
                    Integer.parseInt(fields[0]),
                    Float.parseFloat(fields[1]),
                    Float.parseFloat(fields[2]),
                    Float.parseFloat(fields[3]),
                    Float.parseFloat(fields[4]),
                    Float.parseFloat(fields[5]),
                    fields[6].equals("1"),
                    fields[7].equals("1"),
                    Integer.parseInt(fields[8]));
        }

        Vec3 transform(Vec3 p) {
            return quarterTurn ? new Vec3(-p.y() + 2, p.x() - 3, p.z()) : p;
        }
    }

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    static void run() {
        for (float scale : new float[] {.25F, 1F, 4F}) {
            var zero = Vec3.ZERO;
            var left = new Vec3(-2 * scale, 0, 0);
            var right = new Vec3(2 * scale, 0, 0);
            var tangent = new Vec3(0, scale, 0);
            var vertical = new Vec3(0, 0, 2 * scale);
            check(
                    sweptGap(left, left, right, right, scale) == 3 * scale
                            && sweptGap(left, right, right, left, scale) == -scale
                            && sweptGap(zero, zero, tangent, tangent, scale) == 0
                            && sweptGap(zero, zero, vertical, vertical, scale) == scale
                            && sweptGap(zero, zero, zero, zero, scale) == -scale,
                    "independent oracle: crossing, tangent, vertical, coincident and clear");
        }

        var resource = JavaCapsuleReservationsTest.class.getResourceAsStream("/reserved-capsules.csv");
        check(resource != null, "shared capsule corpus packaged");
        try (var reader = new BufferedReader(new InputStreamReader(resource, StandardCharsets.UTF_8))) {
            int count = 0;
            for (var line = reader.readLine(); line != null; line = reader.readLine()) {
                execute(Fixture.parse(line));
                ++count;
            }
            check(count == 48, "all shared capsule fixtures consumed");
        } catch (IOException error) {
            throw new UncheckedIOException(error);
        }
    }

    private static List<NavigationEngineAgent> agents(NavigationEngine engine, Fixture fixture) {
        var agents = new ArrayList<NavigationEngineAgent>();
        for (int i = 0; i < 4; ++i) {
            agents.add(engine.agent(s -> s.radius(.3F)
                    .height(fixture.height())
                    .speed(fixture.speed())
                    .acceleration(fixture.acceleration())
                    .deceleration(fixture.deceleration())
                    .jerk(fixture.jerk())
                    .movement(MovementControllerConfig.defaults().arrivalRadius(3))));
        }
        return agents;
    }

    private static void execute(Fixture fixture) {
        var sdk = RGN.loadDefault();
        var geometry =
                new TriangleMesh(new float[] {-16, -16, 0, 16, 16, 0, -16, 16, 0, -16, -16, 0, 16, -16, 0, 16, 16, 0});
        try (var engine = sdk.createNavigationEngine();
                var table = sdk.reservations(s -> s.maximumAgents(8)
                        .maximumPoints(65536)
                        .delayStepSeconds(.05)
                        .maximumDelaySteps(fixture.delaySteps()))) {
            engine.buildGround(
                    geometry,
                    new Bounds3(new Vec3(-16, -16, -1), new Vec3(16, 16, 4)),
                    GroundNavigationConfig.defaults());
            var agents = agents(engine, fixture);
            try {
                table.advance(1, 0);
                var observations = new ArrayList<NavigationReservationObservation>();
                var states = new MovementState[4];
                var goal = fixture.transform(new Vec3(8, 0, 0));
                for (int i = 0; i < agents.size(); ++i) {
                    states[i] = MovementState.stationaryAt(fixture.transform(new Vec3(-8, (i - 1.5F) * 2, 0)));
                    agents.get(i)
                            .reservations(ReservationExecution.of(table, 1, i + 1)
                                    .body(fixture.height() * .5F, new Vec3(0, 0, fixture.height() * .5F)));
                    observations.add(new NavigationReservationObservation(agents.get(i), states[i]));
                }
                if (fixture.reverse()) Collections.reverse(observations);
                var accepted = engine.navigateReservationCatalog(
                        table,
                        observations,
                        List.of(goal, goal, goal, goal),
                        s -> s.strategy(ReservationRouteAlgorithm.ARRIVAL_SUBREGIONS),
                        s -> s.cbs(c -> c.search(ReservationCbsSearchAlgorithm.BOUNDED_ARRIVAL)
                                        .factor(1.25)
                                        .budget(ReservationCbsBudgetMode.TIME_AND_MEMORY)
                                        .seconds(1)
                                        .nodes(0)
                                        .expansions(0)
                                        .bytes(64L * 1024 * 1024))
                                .step(.03125F)
                                .steps(8192)
                                .points(65536)
                                .delay(true)
                                .margin(.05F));
                check(
                        accepted.recovery().status() == PathResultStatus.SUCCESS
                                && accepted.fineQueries() == 16
                                && accepted.preparedRoutes() > 4
                                && accepted.metrics().peakAdmittedBytes() <= 64L * 1024 * 1024,
                        "FFM capsule subset catalog admitted under the public budget");
                check(
                        accepted.preparation().preparedAgents() == 4
                                && accepted.preparation().suppliedPoints() > 0
                                && accepted.preparation().suppliedPoints() <= 65536
                                && !accepted.preparation().pointLimited(),
                        "FFM acquisition receipt agrees with the complete native cohort");
                var compatible = new ReservationCatalogResult(
                        accepted.recovery(),
                        accepted.selectedRoutes(),
                        accepted.metrics(),
                        accepted.fineQueries(),
                        accepted.preparedRoutes(),
                        accepted.peakRetainedPreparationBytes());
                check(
                        compatible.selectedRoutes().equals(accepted.selectedRoutes())
                                && compatible.preparation().preparedAgents() == 0
                                && compatible.preparation().suppliedPoints() == 0
                                && !compatible.preparation().pointLimited(),
                        "legacy constructor retains selection and uses unreported metadata");
                var playback = play(agents, table, states, goal, fixture);
                System.out.println("capsule-case " + fixture.id() + " Java arrived=4 trace="
                        + Long.toUnsignedString(playback.trace()) + " frames=" + playback.frames()
                        + " gap=" + playback.minimumGap());
            } finally {
                agents.forEach(NavigationEngineAgent::close);
            }
        }
    }

    private record Playback(long trace, int frames, double minimumGap) {}

    private static Playback play(
            List<NavigationEngineAgent> agents,
            Reservations table,
            MovementState[] states,
            Vec3 goal,
            Fixture fixture) {
        var arrived = new boolean[4];
        int count = 0;
        long trace = 0xcbf29ce484222325L;
        float dt = .03125F;
        int frames = 0;
        double minimumGap = Double.POSITIVE_INFINITY;
        for (int frame = 0; frame < 1920 && count < 4; ++frame) {
            var previous = states.clone();
            table.advance(1, frame * (double) dt);
            for (int i = 0; i < agents.size(); ++i) {
                if (arrived[i]) continue;
                var command = agents.get(i).update(states[i], dt);
                check(
                        command.movement().valid() && command.destination().equals(goal),
                        "FFM capsule execution retains requested destination");
                var motion = command.movement();
                var p = states[i].position();
                var v = motion.desiredVelocity();
                states[i] = new MovementState(
                        new Vec3(p.x() + v.x() * dt, p.y() + v.y() * dt, p.z() + v.z() * dt),
                        v,
                        motion.desiredAcceleration(),
                        motion.desiredForward(),
                        motion.desiredUp());
                check(states[i].up().equals(Vec3.UP), "FFM capsule centre follows upright Ground motion");
                if (command.state() == NavigationEngineAgentState.SUCCEEDED) {
                    arrived[i] = true;
                    ++count;
                }
            }
            minimumGap = Math.min(minimumGap, auditSweeps(previous, states, fixture.height()));
            ++frames;
            for (var state : states) trace = hash(trace, state.position());
        }
        check(count == 4, "FFM capsules arrive within the observation window");
        for (var state : states) {
            check(
                    sweptGap(state.position(), state.position(), goal, goal, 0) <= 3,
                    "FFM capsule stop lies in the original requested region");
            check(
                    state.velocity().equals(Vec3.ZERO) && state.acceleration().equals(Vec3.ZERO),
                    "FFM capsule arrival is at rest");
        }
        return new Playback(trace, frames, minimumGap);
    }

    private static double auditSweeps(MovementState[] previous, MovementState[] states, float height) {
        double minimum = Double.POSITIVE_INFINITY;
        for (int i = 0; i < states.length; ++i)
            for (int j = 0; j < i; ++j) {
                double gap = sweptGap(
                        previous[i].position(),
                        states[i].position(),
                        previous[j].position(),
                        states[j].position(),
                        height);
                check(gap >= -1e-6, "FFM enclosing spheres disjoint throughout tick");
                minimum = Math.min(minimum, gap);
            }
        return minimum;
    }

    private static long hash(long hash, Vec3 point) {
        for (float component : new float[] {point.x(), point.y(), point.z()}) {
            int bits = Float.floatToRawIntBits(component);
            for (int octet = 0; octet < 4; ++octet) {
                hash ^= (bits >>> (octet * 8)) & 255;
                hash *= 1099511628211L;
            }
        }
        return hash;
    }

    private static double sweptGap(Vec3 a, Vec3 a1, Vec3 b, Vec3 b1, float height) {
        double[] relative = {(double) a.x() - b.x(), (double) a.y() - b.y(), (double) a.z() - b.z()};
        double[] delta = {
            ((double) a1.x() - b1.x()) - relative[0],
            ((double) a1.y() - b1.y()) - relative[1],
            ((double) a1.z() - b1.z()) - relative[2]
        };
        double dot = 0, square = 0;
        for (int axis = 0; axis < 3; ++axis) {
            dot += relative[axis] * delta[axis];
            square += delta[axis] * delta[axis];
        }
        double fraction = square > 0 ? Math.min(1., Math.max(0., -dot / square)) : 0;
        double distance = 0;
        for (int axis = 0; axis < 3; ++axis) {
            double component = relative[axis] + fraction * delta[axis];
            distance += component * component;
        }
        return Math.sqrt(distance) - height;
    }
}
