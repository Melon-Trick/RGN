// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.OptionalLong;
import rgn.geometry.Bounds;
import rgn.geometry.Triangle;
import rgn.geometry.Vec3;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementPhase;
import rgn.movement.SampledMovement;
import rgn.movement.SampledMovementStep;
import rgn.movement.State;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.movement.preparation.PreparationLimits;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.ground.GroundRequest.Limits;
import rgn.navigation.ground.GroundRequest.Mesh;
import rgn.navigation.ground.GroundRequest.Settings;
import rgn.navigation.ground.GroundRequest.Up;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.ExecutionDriver.references;

public final class DimensionContract {
    private enum Scene { PLANE, STACKED, RAMP }

    private record Rectangle(double left, double right, double bottom, double top) {}

    private static final Rectangle OBSTACLE = new Rectangle(6, 12, 3, 9);
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Vec3 START = new Vec3(2, 0, 4), GOAL = new Vec3(16, 0, 4);
    private static final Revision WORLD = new Revision(1, 1), REQUEST = new Revision(2, 1);
    private static final Revision EXECUTION = new Revision(4, 1);
    private static final double HALF_X = .5, ERROR = 1e-7, STEP = .125;
    private static final double RAMP_GRADE = .25, RAMP_SHUTTER_X = 9;
    private static final long BODY = 42, WORK = 4_000_000;

    private DimensionContract() {}

    public static void main(String[] args) throws Exception {
        var planner = GroundPlanner.load(Path.of(args[0]));
        var slim = new Host(Scene.PLANE, ZERO, false, .375);
        var wide = new Host(Scene.PLANE, ZERO, false, 1.625);
        double lower = journey(planner, slim, fixture(slim, START, GOAL, 512), 1);
        double upper = journey(planner, wide, fixture(wide, START, GOAL, 512), 2);
        require(upper > lower && slim.collisions > 0 && wide.collisions > 0,
            "different footprint detours");
        var rotated = new Host(Scene.PLANE, new Vec3(128, -32, 64), true, .375);
        journey(planner, rotated, fixture(rotated, START, GOAL, 512), 1);
        anchorCases(planner);
        var preparation = MovementPreparation.load(Path.of(args[0]));
        excursion(preparation, new Host(Scene.PLANE, ZERO, false, .375));
        excursion(preparation, new Host(Scene.PLANE, rotated.origin, true, .375));
        var levels = new Host(Scene.STACKED, ZERO, false, .375);
        reject(planner, levels, fixture(levels, START, new Vec3(2, 3, 4), 512), Status.NO_PATH);
        require(levels.seenSupports == 6,
            "two coincident projections preserve their support identities");
        reliefFrames(planner);
        System.out.printf(
            "dimension Java: lower=%.0f upper=%.0f, anchors, swept refusal, frames, stacked levels and ramp%n",
            lower, upper);
    }

    private static GroundRequest fixture(Host host, Vec3 start, Vec3 goal, int sourceStates) {
        var triangles = new ArrayList<Triangle>();
        if (host.scene == Scene.PLANE) {
            rectangle(host, new Rectangle(0, 6, 0, 14), 0, triangles);
            rectangle(host, new Rectangle(12, 18, 0, 14), 0, triangles);
            rectangle(host, new Rectangle(6, 12, 0, 3), 0, triangles);
            rectangle(host, new Rectangle(6, 12, 9, 14), 0, triangles);
        } else {
            rectangle(host, new Rectangle(0, 18, 0, 14), 0, triangles);
            if (host.scene == Scene.STACKED) {
                rectangle(host, new Rectangle(0, 18, 0, 14), 3, triangles);
            }
        }
        var mesh = new Mesh(triangles, host.origin, host.rotated ? Up.NEGATIVE_Z : Up.POSITIVE_Y,
            new Bounds(new Vec3(-1, -1, -1), new Vec3(19, 7, 15)), .25, .25, 1, .25, .5, .0001, 45,
            1.3F, 12, 0, 0, 6);
        var motion = new CubicMovement(new Revision(3, 1), 32, 64, 16, 2, 5, 1, 1, 0, 0,
            host.scene == Scene.RAMP ? MovementMetric.SPATIAL : MovementMetric.GRAVITY_PLANE,
            Contact.CONTINUOUS_SUPPORT, EndpointSupport.REQUIRED);
        var strategy = host.rotated && host.scene == Scene.PLANE ? SearchStrategy.DIJKSTRA
                                                                 : SearchStrategy.A_STAR;
        var settings = new Settings(strategy, 2, .5, ERROR, ERROR, ERROR, STEP);
        var limits = new Limits(WORK, 4096, 1 << 20, 1 << 20, 16384, sourceStates, 1 << 20, 512,
            4096, 1 << 20, 1 << 16, 4096, 32, 1 << 18, 1 << 18, 4096, 1);
        return new GroundRequest(WORLD, REQUEST, BODY, mesh,
            host.rotated ? new Vec3(0, 0, 8) : new Vec3(0, -8, 0), host.at(start), host.at(goal),
            List.of(motion), settings, limits);
    }

    private static void rectangle(Host host, Rectangle rect, double y, List<Triangle> triangles) {
        double leftY = host.scene == Scene.RAMP ? rect.left() * RAMP_GRADE : y;
        double rightY = host.scene == Scene.RAMP ? rect.right() * RAMP_GRADE : y;
        var a = host.world(new Vec3(rect.left(), leftY, rect.bottom()));
        var b = host.world(new Vec3(rect.left(), leftY, rect.top()));
        var c = host.world(new Vec3(rect.right(), rightY, rect.top()));
        var d = host.world(new Vec3(rect.right(), rightY, rect.bottom()));
        triangles.add(new Triangle(a, b, c));
        triangles.add(new Triangle(a, c, d));
    }

    private static Report finish(NavigationPlan plan) {
        var report = plan.report();
        for (int i = 0; report.status() == Status.PLANNING && i < 16; ++i) {
            report = plan.advance(512);
        }
        require(report.work() <= WORK, "bounded planning");
        return report;
    }

    private static double journey(
        GroundPlanner planner, Host host, GroundRequest input, int expectedPassage) {
        try (var plan = planner.open(input, host, host::anchor)) {
            var planned = finish(plan);
            require(planned.status() == Status.READY && planned.phases() > 0 && host.anchors == 2,
                "dimensional route " + planned);
            var driver = new ExecutionDriver(BODY, WORLD, input.start());
            var execution = plan.admit(EXECUTION);
            int passage = 0;
            for (int i = 0; i < 256 && execution.report().phase() != Phase.COMPLETED; ++i) {
                var command = execution.propose(driver.current, STEP).command().orElseThrow();
                require(command.execution().equals(EXECUTION),
                    "single owner for every dimensional phase");
                var receipt = driver.apply(command, references(execution, command));
                var p = host.local(driver.current.state().position());
                require(host.support(p) == driver.current.state().support().orElse(0)
                        && driver.current.state().support().isPresent(),
                    "observed body stays on its physical surface");
                if (host.scene == Scene.RAMP) {
                    var velocity = driver.current.state().velocity();
                    double vertical = host.rotated ? -velocity.z() : velocity.y();
                    require(Math.abs(vertical - velocity.x() * RAMP_GRADE) <= ERROR,
                        "observed velocity stays tangent to the ramp");
                }
                if (host.scene == Scene.PLANE && p.x() >= OBSTACLE.left()
                    && p.x() <= OBSTACLE.right()) {
                    int side = p.z() < OBSTACLE.bottom() ? 1 : 2;
                    require(passage == 0 || passage == side, "one obstacle passage");
                    passage = side;
                }
                execution.acknowledge(receipt);
            }
            var result = execution.report();
            var arrival = result.arrival().orElseThrow();
            var a = arrival.state().position();
            var b = input.goal().position();
            require(result.phase() == Phase.COMPLETED && result.authority() == Authority.FREE
                    && arrival.equals(driver.current) && arrival.owner().isEmpty()
                    && Math.abs(a.x() - b.x()) < ERROR && Math.abs(a.y() - b.y()) < ERROR
                    && Math.abs(a.z() - b.z()) < ERROR
                    && arrival.state().support().equals(input.goal().support())
                    && passage == expectedPassage,
                "exact observed surface arrival");
            return arrival.time();
        }
    }

    private static void reject(
        GroundPlanner planner, Host host, GroundRequest input, Status expected) {
        try (var plan = planner.open(input, host, host::anchor)) {
            var result = finish(plan);
            require(result.status() == expected, "expected " + expected + " got " + result);
        } catch (PlanningException refusal) {
            require(refusal.report().status() == expected,
                "expected " + expected + " got " + refusal.report());
        }
    }

    private static GroundRequest anchors(GroundRequest input, State start, State goal) {
        return new GroundRequest(input.world(), input.request(), input.body(), input.mesh(),
            input.gravity(), start, goal, input.moves(), input.settings(), input.limits());
    }

    private static void anchorCases(GroundPlanner planner) {
        var host = new Host(Scene.PLANE, ZERO, false, .375);
        var input = fixture(host, START, GOAL, 512);
        var offPlane = new State(new Vec3(16, .25, 4), ZERO, OptionalLong.of(1), 0);
        reject(planner, host, anchors(input, input.start(), offPlane), Status.INVALID);
        require(host.anchors == 2 && host.samples == 0, "target rejected before source queries");
        host.anchors = 0;
        reject(planner, host, anchors(input, offPlane, offPlane), Status.INVALID);
        require(host.anchors == 1 && host.samples == 0, "identical invalid anchors checked once");
        host.anchors = 0;
        var identical = anchors(input, input.start(), input.start());
        try (var plan = planner.open(identical, host, host::anchor)) {
            var result = finish(plan);
            require(result.status() == Status.READY && result.phases() == 0 && host.anchors == 1,
                "valid empty sequence");
            var execution = plan.admit(EXECUTION);
            var observed = new ExecutionDriver(BODY, WORLD, identical.start()).current;
            var arrival = execution.propose(observed, STEP);
            require(arrival.command().isEmpty()
                    && arrival.report().arrival().orElseThrow().equals(observed)
                    && arrival.report().phase() == Phase.COMPLETED
                    && arrival.report().authority() == Authority.FREE,
                "zero-phase arrival observes the body without taking ownership");
        }
        host.overspend = true;
        reject(planner, host, identical, Status.WORK_LIMIT);
        host.overspend = false;
        reject(planner, host, fixture(host, START, GOAL, 2), Status.MEMORY_LIMIT);
        host.unsupported = true;
        reject(planner, host, input, Status.UNSUPPORTED);
        var marker = new IllegalStateException("anchor unavailable");
        try (var unexpected =
                 planner.open(input, host, (body, state, available) -> { throw marker; })) {
            throw new AssertionError(unexpected.report());
        } catch (PlanningException refusal) {
            require(refusal.report().status() == Status.CALLBACK_FAILURE
                    && refusal.getCause() == marker,
                "anchor upcall preserves exception cause");
        }
    }

    private static void excursion(MovementPreparation planner, Host host) {
        var terminal = new Vec3(4, 0, 4);
        var start = host.at(START);
        var end = host.at(terminal);
        var raised = host.world(new Vec3(4, .5, 4));
        var first = start.position();
        var swept = new Bounds(
            new Vec3(Math.min(first.x(), raised.x()), Math.min(first.y(), raised.y()),
                     Math.min(first.z(), raised.z())),
            new Vec3(Math.max(first.x(), raised.x()), Math.max(first.y(), raised.y()),
                     Math.max(first.z(), raised.z())));
        var sampled = new SampledMovement(new Revision(5, 1), start,
            List.of(new SampledMovementStep(end, swept)),
            Contact.CONTINUOUS_SUPPORT, 1, 0, 4096);
        var planar = fixture(host, START, GOAL, 512);
        var request = new MovementSequenceRequest(WORLD, REQUEST, BODY, planar.gravity(), start,
            end, List.of(), List.of(sampled), List.of(new MovementSequenceRequest.Phase(0, end, 1)),
            new PreparationSettings(ERROR, ERROR, ERROR, STEP),
            new PreparationLimits(WORK, 8192, 1, 32, 4096, 1 << 18, 1 << 18, 4096));
        try (var unexpected = planner.prepare(request, host)) {
            throw new AssertionError(unexpected.report());
        } catch (PlanningException refusal) {
            require(refusal.report().status() == Status.REFUSED && host.normalRefusals == 1,
                "off-plane excursion refused with valid endpoints");
        }
        var shortcut = new MovementSequenceRequest(WORLD, REQUEST, BODY, planar.gravity(),
            planar.start(), planar.goal(), planar.moves(),
            List.of(new MovementSequenceRequest.Phase(0, planar.goal(), 2)), request.settings(),
            request.limits());
        try (var unexpected = planner.prepare(shortcut, host)) {
            throw new AssertionError(unexpected.report());
        } catch (PlanningException refusal) {
            require(refusal.report().status() == Status.COLLISION && host.collisions == 1,
                "closed swept collision is preserved in the host's frame");
        }
    }

    private static void reliefFrames(GroundPlanner planner) {
        var start = new Vec3(2, .5, 4);
        var goal = new Vec3(16, 4, 4);
        var reference = new Host(Scene.RAMP, ZERO, false, .375);
        var transformed = new Host(Scene.RAMP, new Vec3(128, -32, 64), true, .375);
        var first = fixture(reference, start, goal, 512);
        var second = fixture(transformed, start, goal, 512);
        double time = journey(planner, reference, first, 0);
        require(time > 0 && Math.abs(time - journey(planner, transformed, second, 0)) <= ERROR,
            "equivalent ramp arrival time");
        reference.rampClosed = true;
        transformed.rampClosed = true;
        reject(planner, reference, first, Status.NO_PATH);
        reject(planner, transformed, second, Status.NO_PATH);
        require(reference.collisions > 0 && transformed.collisions > 0,
            "full-width shutter blocks both ramps");
    }

    private static final class Host implements GroundHost {
        private final Scene scene;
        private final Vec3 origin;
        private final boolean rotated;
        private final double halfZ;
        private int anchors, samples, collisions, normalRefusals, seenSupports;
        private boolean unsupported, overspend, rampClosed;

        Host(Scene scene, Vec3 origin, boolean rotated, double halfZ) {
            this.scene = scene;
            this.origin = origin;
            this.rotated = rotated;
            this.halfZ = halfZ;
        }

        Vec3 world(Vec3 p) {
            return rotated ? new Vec3(origin.x() + p.x(), origin.y() + p.z(), origin.z() - p.y())
                           : new Vec3(origin.x() + p.x(), origin.y() + p.y(), origin.z() + p.z());
        }

        Vec3 local(Vec3 p) {
            return rotated ? new Vec3(p.x() - origin.x(), origin.z() - p.z(), p.y() - origin.y())
                           : new Vec3(p.x() - origin.x(), p.y() - origin.y(), p.z() - origin.z());
        }

        long support(Vec3 p) {
            if (p.x() < HALF_X || p.x() > 18 - HALF_X || p.z() < halfZ || p.z() > 14 - halfZ) {
                return 0;
            }
            return switch (scene) {
                case PLANE -> Math.abs(p.y()) <= ERROR && !hitsObstacle(p, p) ? 1 : 0;
                case STACKED -> Math.abs(p.y() - 3) <= ERROR ? 2 : Math.abs(p.y()) <= ERROR ? 1 : 0;
                case RAMP -> Math.abs(p.y() - p.x() * RAMP_GRADE) <= ERROR ? 1 : 0;
            };
        }

        State at(Vec3 p) {
            long id = support(p);
            return new State(
                world(p), ZERO, id == 0 ? OptionalLong.empty() : OptionalLong.of(id), 0);
        }

        boolean hitsObstacle(Vec3 a, Vec3 b) {
            // Clip the rest-to-rest chord against one expanded rectangle.
            // O(1) time and scratch for this fixed fixture.
            var t = new double[] {0, 1};
            return clip(
                       a.x(), b.x() - a.x(), OBSTACLE.left() - HALF_X, OBSTACLE.right() + HALF_X, t)
                && clip(a.z(), b.z() - a.z(), OBSTACLE.bottom() - halfZ, OBSTACLE.top() + halfZ, t);
        }

        Validation anchor(long body, State anchor, long available) {
            ++anchors;
            require(body == BODY, "anchor body");
            long id = support(local(anchor.position()));
            var valid =
                id != 0 && anchor.support().orElse(0) == id && anchor.velocity().equals(ZERO);
            return new Validation(
                valid ? Status.READY : Status.INVALID, overspend ? available + 1 : 1);
        }

        @Override
        public Sample sample(int polygon, Vec3 point, long available) {
            ++samples;
            var p = local(point);
            double height = scene == Scene.RAMP         ? p.x() * RAMP_GRADE
                : scene == Scene.STACKED && p.y() > 1.5 ? 3
                                                        : 0;
            var state = at(new Vec3(p.x(), height, p.z()));
            if (state.support().isEmpty()) {
                return new Sample(Status.ABSENT, null, 1);
            }
            seenSupports |= 1 << state.support().getAsLong();
            return new Sample(Status.READY, state, 1);
        }

        @Override
        public Validation validate(long body, MovementPhase phase, Bounds bounds, long available) {
            require(body == BODY, "phase body");
            if (unsupported) {
                return new Validation(Status.UNSUPPORTED, 1);
            }
            var a = local(phase.initial().position());
            var b = local(phase.terminal().position());
            long id = support(a);
            if (id == 0 || id != support(b) || phase.initial().support().orElse(0) != id
                || phase.terminal().support().orElse(0) != id) {
                return new Validation(Status.REFUSED, 1);
            }
            if (scene == Scene.PLANE) {
                if (Math.abs(local(bounds.minimum()).y()) > ERROR
                    || Math.abs(local(bounds.maximum()).y()) > ERROR) {
                    ++normalRefusals;
                    return new Validation(Status.REFUSED, 1);
                }
                if (hitsObstacle(a, b)) {
                    ++collisions;
                    return new Validation(Status.COLLISION, 1);
                }
            }
            // The rest-to-rest chord sweeps this interval across the full-width shutter.
            if (scene == Scene.RAMP && rampClosed
                && Math.min(a.x(), b.x()) - HALF_X <= RAMP_SHUTTER_X
                && Math.max(a.x(), b.x()) + HALF_X >= RAMP_SHUTTER_X) {
                ++collisions;
                return new Validation(Status.COLLISION, 1);
            }
            return new Validation(Status.READY, 1);
        }
    }

    private static boolean clip(double point, double delta, double low, double high, double[] t) {
        if (delta == 0) {
            return point >= low && point <= high;
        }
        double a = (low - point) / delta, b = (high - point) / delta;
        t[0] = Math.max(t[0], Math.min(a, b));
        t[1] = Math.min(t[1], Math.max(a, b));
        return t[0] <= t[1];
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
