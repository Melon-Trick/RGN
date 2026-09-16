package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.NavigationShape;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.avoidance.AvoidanceSystem;
import fr.vriege.beyondthestar.navigation.avoidance.ContextSteering;
import fr.vriege.beyondthestar.navigation.avoidance.OrcaAvoidance;
import fr.vriege.beyondthestar.navigation.avoidance.PairParameters;
import fr.vriege.beyondthestar.navigation.steering.SteeringMode;
import fr.vriege.beyondthestar.navigation.steering.SteeringSetup;
import fr.vriege.beyondthestar.navigation.world.NavigationVolume;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import fr.vriege.beyondthestar.runtime.NativeVersion;

/** Real FFM simulation, collision separation, optional-module and ownership contracts. */
final class JavaAvoidanceTest {
    private JavaAvoidanceTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        if (!sdk.version().capabilities().contains(NativeVersion.Capability.AVOIDANCE)) {
            rejected(() -> sdk.createOrcaAvoidance(), NativeStatus.NOT_SUPPORTED);
            rejected(() -> sdk.createContextSteering(), NativeStatus.NOT_SUPPORTED);
            return;
        }
        velocityPlane(sdk);
        var bounds = new Bounds3(new Vec3(-16, -16, -16), new Vec3(16, 16, 16));
        try (var volume = sdk.createVolume(new VolumeConfig(bounds, 1, 32768, 32768, 16))) {
            for (boolean context : new boolean[] {false, true}) {
                for (var mode : SteeringMode.values()) campaign(sdk, volume, context, mode);
                crossing(sdk, volume, context);
            }
            contextPolicies(sdk, volume);
            ownership(sdk, bounds);
        }
        rejected(() -> sdk.createOrcaAvoidance(c -> c.timeStep(0)), NativeStatus.INVALID_ARGUMENT);
        rejected(
                () -> sdk.createContextSteering(
                        c -> c.defaultPair(PairParameters.configured(p -> p.avoidanceWeight(-1)))),
                NativeStatus.INVALID_ARGUMENT);
        var closed = sdk.createOrcaAvoidance();
        closed.close();
        closed.close();
        try {
            closed.setPosition(1, Vec3.ZERO);
            throw new AssertionError("closed buffer reused");
        } catch (IllegalStateException expected) {
        }
        System.out.println("Java avoidance: 16 native mode campaigns, crossing, shapes, policies, lifecycle passed");
    }

    private static void velocityPlane(BeyondTheStars sdk) {
        try (var solver = sdk.createOrcaAvoidance(c -> c.timeStep(.05f))) {
            long first = solver.addAgent(
                    new Vec3(-3, 0, 0),
                    c -> c.velocityPlaneNormal(new Vec3(0, 0, 3)).maximumSpeed(2));
            long second = solver.addAgent(
                    new Vec3(3, 0, .01f), c -> c.velocityPlaneNormal(Vec3.UP).maximumSpeed(2));
            for (int frame = 0; frame < 200; ++frame) {
                float vertical = frame < 100 ? .2f : -.1f;
                solver.setPreferredVelocity(first, new Vec3(1, 0, vertical));
                solver.setPreferredVelocity(second, new Vec3(-1, 0, vertical));
                solver.step();
                check(
                        Math.abs(solver.state(first).velocity().z() - vertical) < .0001f,
                        "native planar policy lost normal velocity through FFM");
                check(
                        Math.abs(solver.state(second).velocity().z() - vertical) < .0001f,
                        "per-agent plane changed during a reciprocal encounter");
            }
        }
    }

    private static AvoidanceSystem create(BeyondTheStars sdk, boolean context) {
        return context
                ? sdk.createContextSteering(c -> c.timeStep(.05f).maximumNeighbours(32))
                : sdk.createOrcaAvoidance(c -> c.timeStep(.05f).maximumNeighbours(32));
    }

    private static long add(AvoidanceSystem solver, Vec3 position) {
        return solver instanceof OrcaAvoidance orca
                ? orca.addAgent(position, c -> c.maximumSpeed(2))
                : ((ContextSteering) solver).addAgent(position, c -> c.maximumSpeed(2));
    }

    private static void campaign(BeyondTheStars sdk, NavigationVolume volume, boolean context, SteeringMode mode) {
        try (var solver = create(sdk, context)) {
            var start = mode == SteeringMode.ORBIT ? new Vec3(4, 0, 4) : new Vec3(0, 0, 4);
            long agent = add(solver, start);
            for (int frame = 0; frame < 240; ++frame) {
                float time = frame * .05f;
                boolean moving = mode == SteeringMode.PURSUE
                        || mode == SteeringMode.EVADE
                        || mode == SteeringMode.MATCH_VELOCITY;
                var targetVelocity = moving ? new Vec3(.4f, .3f, .2f) : Vec3.ZERO;
                var target = mode == SteeringMode.ORBIT
                        ? new Vec3(0, 0, 4)
                        : new Vec3(
                                2 + targetVelocity.x() * time,
                                targetVelocity.y() * time,
                                4 + targetVelocity.z() * time);
                solver.setIntent(
                        agent,
                        SteeringSetup.configured(
                                c -> c.mode(mode).target(target).targetVelocity(targetVelocity)),
                        Vec3.FORWARD);
                solver.step(volume);
                var state = solver.state(agent);
                check(state.velocity().lengthSquared() <= 4.0005f, "speed cap exceeded");
            }
            var end = solver.state(agent).position();
            if (mode == SteeringMode.STOP) check(end.equals(start), "stopped actor moved");
            if (mode == SteeringMode.FLEE || mode == SteeringMode.EVADE)
                check(end.x() < start.x() - 1, "escape approached threat");
            if (mode == SteeringMode.ARRIVE) check(Math.abs(end.x() - 2) < .2f, "arrival did not converge");
            if (mode == SteeringMode.ORBIT)
                check(Math.abs(distance(end, new Vec3(0, 0, 4)) - 4) < .5f, "orbit radius lost");
            solver.removeAgent(agent);
            check(solver.agentCount() == 0, "remove count stale");
            rejected(() -> solver.state(agent), NativeStatus.INVALID_ARGUMENT);
        }
    }

    private static void crossing(BeyondTheStars sdk, NavigationVolume volume, boolean context) {
        try (var solver = create(sdk, context)) {
            long a = add(solver, new Vec3(-5, -.25f, 4));
            long b = add(solver, new Vec3(5, .25f, 4));
            var left = SteeringSetup.configured(c -> c.target(new Vec3(5, -.25f, 4)));
            var right = SteeringSetup.configured(c -> c.target(new Vec3(-5, .25f, 4)));
            for (int frame = 0; frame < 300; ++frame) {
                solver.setIntent(a, left, Vec3.FORWARD);
                solver.setIntent(b, right, Vec3.FORWARD);
                solver.step(volume);
                check(
                        distance(solver.state(a).position(), solver.state(b).position()) >= .999f,
                        "native actors overlap");
            }
            check(
                    solver.state(a).position().x() > 3
                            && solver.state(b).position().x() < -3,
                    "crossing stalled");
        }
    }

    private static void contextPolicies(BeyondTheStars sdk, NavigationVolume volume) {
        try (var solver = sdk.createContextSteering(c -> c.predictionTime(2)
                .wallPadding(.2f)
                .pathWeight(3)
                .velocityContinuityWeight(.25f)
                .stuckSpeedThreshold(.1f)
                .stuckDuration(.5f)
                .recoveryDuration(.8f))) {
            long agent = solver.addAgent(
                    new Vec3(-4, 0, 4),
                    c -> c.shape(NavigationShape.capsule(.3f, .4f, Vec3.UP))
                            .maximumAcceleration(4)
                            .priority(2)
                            .group(7));
            long obstacle = solver.addObstacle(
                    new Vec3(0, 0, 4),
                    NavigationShape.orientedBox(new Vec3(1, .5f, .5f), Vec3.FORWARD, Vec3.UP),
                    Vec3.ZERO);
            solver.setPairParameters(
                    agent,
                    obstacle,
                    p -> p.repulsionWeight(2)
                            .cohesionWeight(.1f)
                            .repulsionDistance(3)
                            .cohesionDistance(5));
            solver.setVelocity(obstacle, new Vec3(0, .25f, 0));
            solver.setPosition(obstacle, new Vec3(0, 2, 4));
            solver.setPreferredVelocity(agent, new Vec3(1, 0, 0));
            solver.step(volume);
            check(solver.state(agent).velocity().lengthSquared() <= .04001f, "acceleration policy lost");
            check(solver.state(obstacle).position().equals(new Vec3(0, 2, 4)), "host-controlled obstacle integrated");
            solver.clearPairParameters(agent, obstacle);
            solver.setShape(agent, NavigationShape.sphere(.4f));
            rejected(() -> solver.setShape(agent, NavigationShape.sphere(-1)), NativeStatus.INVALID_ARGUMENT);
            solver.removeAgent(obstacle);
            rejected(
                    () -> solver.setPairParameters(agent, obstacle, PairParameters.defaults()),
                    NativeStatus.INVALID_ARGUMENT);
        }
    }

    private static void ownership(BeyondTheStars sdk, Bounds3 bounds) {
        var other = BeyondTheStars.loadDefault();
        try (var solver = sdk.createOrcaAvoidance();
                var volume = other.createVolume(VolumeConfig.defaults(bounds, 1))) {
            try {
                solver.step(volume);
                throw new AssertionError("cross-library resource accepted");
            } catch (IllegalArgumentException expected) {
            }
        }
    }

    private static float distance(Vec3 a, Vec3 b) {
        float x = a.x() - b.x(), y = a.y() - b.y(), z = a.z() - b.z();
        return (float) Math.sqrt(x * x + y * y + z * z);
    }

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    private static void rejected(Runnable call, NativeStatus expected) {
        try {
            call.run();
            throw new AssertionError("invalid operation accepted");
        } catch (NativeException error) {
            check(error.status() == expected, "unexpected native rejection: " + error);
        }
    }
}
