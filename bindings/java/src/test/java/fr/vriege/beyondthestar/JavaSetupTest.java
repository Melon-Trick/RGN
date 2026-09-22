package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.engine.NavigationAgentSetup;
import fr.vriege.beyondthestar.navigation.engine.NavigationTransitionMotion;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingCurve;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingOptimizer;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraint;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import fr.vriege.beyondthestar.runtime.NativeVersion;
import java.util.ArrayList;
import java.util.List;

/** Callback setup contracts exercised against real native resources and collision upcalls. */
final class JavaSetupTest {
    private JavaSetupTest() {}

    static void run() {
        BeyondTheStars sdk = BeyondTheStars.loadDefault();
        TriangleMesh empty = new TriangleMesh(new float[0]);
        var leftBounds = new Bounds3(Vec3.ZERO, new Vec3(4, 4, 4));
        var rightBounds = new Bounds3(new Vec3(6, 0, 0), new Vec3(10, 4, 4));
        var start = new Vec3(1, 1, 1);
        var goal = new Vec3(3, 3, 1);
        try (var engine = sdk.createNavigationEngine()) {
            var left = engine.geometry().volume(empty, leftBounds, v -> v.voxelSize(0.5F));
            var right = engine.geometry().volume(empty, rightBounds, v -> v.voxelSize(0.5F));
            try (var comfortable = engine.agent(a -> a.flight()
                    .smoothing(s -> s.curve(SmoothingCurve.CENTRIPETAL_CATMULL_ROM)
                            .optimizer(SmoothingOptimizer.GRADIENT_DESCENT)
                            .maximumKnotOffset(.5F)
                            .curvatureWeight(4))
                    .routing(r -> r.extraClearance(.1F)
                            .clearanceWeight(2)
                            .slopeWeight(1)
                            .actionWeight(3)))) {
                if (comfortable.navigate(start, goal).pathStatus() != NativeStatus.SUCCESS)
                    throw new AssertionError("smoothing/routing callback did not cross the ABI");
            }
            var domains = new ArrayList<>(List.of(NavigationDomains.VOLUME));
            NavigationAgentSetup[] captured = new NavigationAgentSetup[1];
            var profile = AgentProfile.defaults().withDomains(domains);
            try (var configured = engine.agent(a -> {
                        captured[0] = a;
                        a.settings(profile).speed(2).domains(domains).flight().flight();
                    });
                    var direct = engine.createAgent(profile, MovementControllerConfig.defaults())) {
                domains.clear();
                captured[0].radius(-1); // A retained setup cannot mutate the published agent.
                for (boolean reverse : new boolean[] {false, true}) {
                    var a = reverse ? goal : start;
                    var b = reverse ? start : goal;
                    if (configured.navigate(a, b).pathStatus() != NativeStatus.SUCCESS
                            || direct.navigate(a, b).pathStatus() != NativeStatus.SUCCESS)
                        throw new AssertionError("setup must retain the published agent policy");
                    try (var actual = configured.route();
                            var expected = direct.route()) {
                        if (!actual.points().equals(expected.points())
                                || !actual.info().equals(expected.info()))
                            throw new AssertionError("setup must preserve the native route and metrics");
                    }
                }
            }
            try (var flying = engine.agent(a -> a.radius(0.2F).height(1).flight());
                    var walker = engine.agent(a -> a.radius(0.2F).height(1));
                    var revoked = engine.agent(a -> a.flight().domains(List.of(NavigationDomains.GROUND)))) {
                if (flying.navigate(start, goal).pathStatus() != NativeStatus.SUCCESS)
                    throw new AssertionError("flight permission must cross FFM");
                for (var denied : List.of(walker, revoked)) {
                    try {
                        denied.navigate(start, goal);
                        throw new AssertionError("world data must not grant flight to a ground-only agent");
                    } catch (NativeException expected) {
                        if (expected.status() != NativeStatus.NO_PATH) throw expected;
                    }
                }
            }
            try {
                engine.agent(a -> a.radius(-1));
                throw new AssertionError("invalid final agent configuration accepted");
            } catch (IllegalArgumentException expected) {
                // Existing AgentProfile validation owns this refusal.
            }
            var sentinel = new IllegalStateException("configuration aborted");
            long retained = engine.runtimeStats().retainedPayloadBytes();
            try {
                engine.geometry().volume(empty, leftBounds, v -> {
                    throw sentinel;
                });
                throw new AssertionError("throwing world setup accepted");
            } catch (IllegalStateException expected) {
                if (expected != sentinel) throw expected;
            }
            if (engine.runtimeStats().retainedPayloadBytes() != retained)
                throw new AssertionError("throwing callback published native resources");

            var entry = new Vec3(3, 1, 1);
            var exit = new Vec3(7, 1, 1);
            List<Vec3> guide = new ArrayList<>(List.of(entry, new Vec3(5, 1, 1), exit));
            int[] sweeps = {0};
            boolean[] blocked = {false};
            TrajectoryConstraint collision = new TrajectoryConstraint() {
                @Override
                public TrajectoryConstraintStamp stamp() {
                    return new TrajectoryConstraintStamp(7, 9, 1);
                }

                @Override
                public boolean contains(Vec3 point) {
                    return point.y() == 1;
                }

                @Override
                public boolean permitsSegment(Vec3 a, Vec3 b, float radius) {
                    sweeps[0]++;
                    return !blocked[0] && radius == 0.2F && a.y() == 1 && b.y() == 1;
                }
            };
            long first = engine.connect(
                    left,
                    right,
                    link -> link.at(entry, exit)
                            .bidirectional(true)
                            .physics(p -> p.motion(NavigationTransitionMotion.GUIDED)
                                    .maximumSpeed(5)
                                    .guidePoints(guide))
                            .collision(collision, 0.2F));
            if (first == 0 || sweeps[0] != 4) throw new AssertionError("guided setup bypassed native collision");
            blocked[0] = true;
            try {
                engine.connect(
                        left,
                        right,
                        link -> link.at(entry, exit)
                                .physics(p -> p.motion(NavigationTransitionMotion.GUIDED)
                                        .maximumSpeed(5)
                                        .guidePoints(guide))
                                .collision(collision, 0.2F));
                throw new AssertionError("blocked guided setup published a connection");
            } catch (NativeException expected) {
                // Whole-segment native certification rejects the supplied collision snapshot.
            }
            try {
                engine.connect(left, right, link -> {
                    throw sentinel;
                });
                throw new AssertionError("throwing connection setup accepted");
            } catch (IllegalStateException expected) {
                if (expected != sentinel) throw expected;
            }
            long next = engine.connect(left, right, link -> link.at(entry, exit));
            if (next != first + 1) throw new AssertionError("rejected setups modified the graph");
            try {
                engine.connect(left, right, link -> link.bidirectional(true));
                throw new AssertionError("missing endpoints accepted");
            } catch (IllegalStateException expected) {
                // A connection never silently substitutes zero endpoints.
            }
        }

        var plane = new TriangleMesh(new float[] {0, 0, 0, 12, 0, 0, 12, 12, 0, 0, 0, 0, 12, 12, 0, 0, 12, 0});
        try (var engine = sdk.createNavigationEngine()) {
            var surface = engine.geometry().surface(plane, s -> s.edgeWeldTolerance(0.001F));
            if (surface.domain() != NavigationDomains.SURFACE) throw new AssertionError("surface setup domain");
        }
        // Ground is optional in the minimal native SDK used by this same suite.
        if (sdk.version().capabilities().contains(NativeVersion.Capability.GROUND_NAVIGATION)) {
            try (var engine = sdk.createNavigationEngine()) {
                var bounds = new Bounds3(new Vec3(-1, -1, -1), new Vec3(13, 13, 3));
                var ground = engine.geometry()
                        .ground(plane, bounds, g -> g.agentRadius(0.3F).maximumGeneratedLinks(0));
                if (ground.domain() != NavigationDomains.GROUND) throw new AssertionError("ground setup domain");
            }
        }
    }
}
