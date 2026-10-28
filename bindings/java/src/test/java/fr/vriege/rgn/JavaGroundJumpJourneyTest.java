package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.TriangleMesh;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.NavigationActions;
import fr.vriege.rgn.navigation.NavigationDomains;
import fr.vriege.rgn.navigation.engine.NavigationEngine;
import fr.vriege.rgn.navigation.engine.NavigationEngineAgent;
import fr.vriege.rgn.navigation.engine.NavigationEngineAgentState;
import fr.vriege.rgn.navigation.engine.NavigationEngineFrame;
import fr.vriege.rgn.navigation.engine.NavigationTransitionMotion;
import fr.vriege.rgn.navigation.engine.actions.NavigationActionOutcome;
import fr.vriege.rgn.navigation.engine.actions.NavigationActionPolicy;
import fr.vriege.rgn.navigation.engine.actions.NavigationActionTarget;
import fr.vriege.rgn.navigation.engine.actions.PendingNavigationAction;
import fr.vriege.rgn.navigation.movement.MovementControllerConfig;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.navigation.movement.MovementSupport;
import fr.vriege.rgn.runtime.NativeException;
import fr.vriege.rgn.runtime.NativeStatus;
import java.util.List;

/** Same generated two-platform journey as C++/C, through the public FFM API.
 * Contacts and flight are simulated by this host; Java contains no navigation algorithm. */
final class JavaGroundJumpJourneyTest {
    private static final float TICK = .03125F;

    private JavaGroundJumpJourneyTest() {}

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    private record Scene(float scale, float offset, boolean rotated, boolean reverse) {
        Vec3 point(float x, float y, float z) {
            return new Vec3(offset + scale * (rotated ? y : x), -offset + scale * (rotated ? x : y), scale * z);
        }

        TriangleMesh geometry() {
            float[] vertices = new float[36];
            int index = 0;
            for (float[] extent : new float[][] {{-4, -1}, {1, 4}}) {
                var a = point(extent[0], -2, 0);
                var b = point(extent[1], -2, 0);
                var c = point(extent[1], 2, 0);
                var d = point(extent[0], 2, 0);
                for (var p : rotated ? new Vec3[] {a, c, b, a, d, c} : new Vec3[] {a, b, c, a, c, d}) {
                    vertices[index++] = p.x();
                    vertices[index++] = p.y();
                    vertices[index++] = p.z();
                }
            }
            return new TriangleMesh(vertices);
        }

        MovementControllerConfig tracking() {
            var base = MovementControllerConfig.defaults();
            return new MovementControllerConfig(
                    .25F * scale,
                    2 * scale,
                    2 * scale,
                    base.minimumProgressDistance(),
                    base.stallTimeoutSeconds(),
                    base.maximumProgressSampleSeconds(),
                    base.motionPlan(),
                    base.maximumPredictionSteps(),
                    .1F * scale,
                    base.predictionMode());
        }

        void publish(NavigationEngine engine) {
            engine.geometry()
                    .ground(
                            geometry(),
                            new Bounds3(point(-5, -3, -1), point(5, 3, 3)),
                            c -> c.cellSize(.25F * scale)
                                    .cellHeight(.1F * scale)
                                    .agentRadius(.2F * scale)
                                    .agentHeight(scale)
                                    .minimumRegionSize(1)
                                    .mergedRegionSize(2)
                                    .maximumGeneratedLinks(64)
                                    .maximumClimb(.6F * scale)
                                    .maximumJumpRise(1.25F * scale)
                                    .maximumJumpDistance(4 * scale)
                                    .maximumFallDistance(3 * scale));
        }
    }

    private static MovementState resting(Vec3 p, MovementSupport support) {
        return new MovementState(p, Vec3.ZERO, Vec3.ZERO, Vec3.FORWARD, Vec3.UP, support);
    }

    private static MovementState integrate(MovementState state, NavigationEngineFrame frame) {
        check(frame.state() != NavigationEngineAgentState.FAILED, "Java generated route refused");
        var c = frame.movement();
        if (!c.valid()) return state;
        var p = state.position();
        var v = c.desiredVelocity();
        return new MovementState(
                new Vec3(p.x() + v.x() * TICK, p.y() + v.y() * TICK, p.z() + v.z() * TICK),
                v,
                c.desiredAcceleration(),
                c.desiredForward(),
                c.desiredUp(),
                state.support());
    }

    private static void rejected(Runnable operation) {
        try {
            operation.run();
            throw new AssertionError("stale or consumed acknowledgement accepted");
        } catch (NativeException expected) {
            check(expected.status() == NativeStatus.INVALID_ARGUMENT, "typed acknowledgement refusal");
        }
    }

    private static MovementState fly(
            RGN sdk, NavigationEngineAgent agent, PendingNavigationAction action, MovementState observed, Scene scene) {
        var landing = action.traversal().landing();
        var from = observed.position();
        float x = landing.x() - from.x(), y = landing.y() - from.y();
        float z = landing.z() - from.z() + 4 * scene.scale;
        float length = (float) Math.sqrt(x * x + y * y + z * z);
        try (var arc = sdk.actionTrajectory(
                from,
                landing,
                0,
                p -> p.motion(NavigationTransitionMotion.BALLISTIC)
                        .durationSeconds(1)
                        .gravity(new Vec3(0, 0, -8 * scene.scale))
                        .entryDirection(new Vec3(x / length, y / length, z / length))
                        .maximumSpeed(8 * scene.scale))) {
            check(arc.sample(0).position().equals(from), "Java launch starts at actual observation");
            var state = observed;
            for (int n = 1; n <= 32; ++n) {
                var sampled = arc.sample(n * TICK);
                var next = new MovementState(
                        sampled.position(),
                        sampled.velocity(),
                        sampled.acceleration(),
                        sampled.forward(),
                        sampled.up(),
                        MovementSupport.UNSUPPORTED);
                check(next.position().z() >= Math.min(state.position().z(), landing.z()), "Java flight above floors");
                check(agent.updateAction(action, state, next, TICK).movement().valid(), "Java host flight admission");
                state = next;
            }
            check(!state.velocity().equals(Vec3.ZERO), "native curve preserves pre-contact velocity");
            check(agent.pendingAction().isPresent(), "endpoint cannot implicitly acknowledge action");
            return state;
        }
    }

    private static void finish(NavigationEngineAgent agent, MovementState observed, Vec3 arrival, float radius) {
        var state = observed;
        for (int n = 0; n < 2048; ++n) {
            var frame = agent.update(state, TICK);
            state = integrate(state, frame);
            if (frame.state() == NavigationEngineAgentState.SUCCEEDED) {
                double x = (double) state.position().x() - arrival.x();
                double y = (double) state.position().y() - arrival.y();
                double z = (double) state.position().z() - arrival.z();
                check(
                        Math.sqrt(x * x + y * y + z * z) <= radius
                                && state.velocity().equals(Vec3.ZERO)
                                && state.acceleration().equals(Vec3.ZERO),
                        "Java arrival at configured radius and full rest");
                return;
            }
        }
        throw new AssertionError("Java post-action arrival budget exhausted");
    }

    private static void exercise(RGN sdk, Scene scene, int outcome) {
        try (var engine = sdk.createNavigationEngine();
                var agent = engine.agent(c -> c.actions(List.of(NavigationActions.GROUND_LINK))
                        .radius(.15F * scene.scale)
                        .height(scene.scale)
                        .speed(2 * scene.scale)
                        .acceleration(8 * scene.scale)
                        .deceleration(8 * scene.scale)
                        .jerk(40 * scene.scale)
                        .movement(scene.tracking()))) {
            scene.publish(engine);
            engine.actions()
                    .register(
                            NavigationActionTarget.DOMAIN,
                            NavigationDomains.GROUND,
                            new NavigationActionPolicy(1, 4).withLandingSupport(true));
            agent.navigate(scene.point(scene.reverse ? 3 : -3, 0, 0), scene.point(scene.reverse ? -3 : 3, 0, 0));
            Vec3 arrival;
            MovementState state;
            try (var plan = agent.motionPlan();
                    var path = plan.sourcePath()) {
                check(
                        plan.segmentCount() == 2
                                && plan.departure(0)
                                        .orElseThrow()
                                        .providerLink()
                                        .isPresent(),
                        "Java generated provider-local route");
                var points = path.points();
                state = resting(points.getFirst().position(), MovementSupport.SUPPORTED);
                arrival = points.getLast().position();
            }
            for (int n = 0; n < 2048; ++n) {
                if (agent.pendingAction().isPresent()) {
                    executePending(sdk, agent, scene, outcome, state, arrival);
                    return;
                }
                state = integrate(state, agent.update(state, TICK));
            }
            throw new AssertionError("Java generated action never dispatched");
        }
    }

    private static void executePending(
            RGN sdk, NavigationEngineAgent agent, Scene scene, int outcome, MovementState state, Vec3 arrival) {
        var action = agent.pendingAction().orElseThrow();
        var provenance = action.traversal().providerLink().orElseThrow();
        check(
                provenance.domain() == NavigationDomains.GROUND
                        && provenance.source() != 0
                        && provenance.reference() != 0,
                "Java generated provenance survives FFM");
        check(agent.pendingAction().orElseThrow().equals(action), "Java polling preserves action clock");
        var stale = new PendingNavigationAction(
                agent,
                action.executionId(),
                action.requestId() + 1,
                action.segmentIndex(),
                action.elapsedSeconds(),
                action.timeoutSeconds(),
                action.traversal(),
                action.requireLandingSupport(),
                action.brakingRequested());
        rejected(() -> agent.completeAction(stale, NavigationActionOutcome.SUCCEEDED));
        if (outcome == 4) {
            agent.cancel();
            check(agent.pendingAction().isEmpty(), "Java cancellation retires action");
        } else {
            var flight = fly(sdk, agent, action, state, scene);
            var support = outcome == 1
                    ? MovementSupport.UNSUPPORTED
                    : outcome == 2 ? MovementSupport.UNKNOWN : MovementSupport.SUPPORTED;
            var landed = resting(outcome == 3 ? action.traversal().takeoff() : flight.position(), support);
            // The host resolves impact explicitly. Native success still revalidates fresh landing/support.
            agent.completeAction(action, NavigationActionOutcome.SUCCEEDED);
            var frame = agent.update(landed, TICK);
            if (outcome != 0) check(frame.state() == NavigationEngineAgentState.FAILED, "Java fresh landing refusal");
            else {
                check(!frame.movement().valid(), "Java acknowledgement cannot spend a second movement tick");
                finish(agent, integrate(landed, frame), arrival, .1F * scene.scale);
            }
        }
        rejected(() -> agent.completeAction(action, NavigationActionOutcome.SUCCEEDED));
    }

    static void run() {
        var sdk = RGN.loadDefault();
        for (int outcome = 0; outcome < 5; ++outcome)
            for (float scale : new float[] {.5F, 1.F, 2.F})
                for (float offset : new float[] {-32.F, 32.F})
                    for (boolean rotated : new boolean[] {false, true})
                        for (boolean reverse : new boolean[] {false, true})
                            exercise(sdk, new Scene(scale, offset, rotated, reverse), outcome);
        System.out.println("java_generated_ground_arrivals=24 unsupported=24 unknown=24 wrong_landing=24 cancelled=24");
    }

    public static void main(String[] args) {
        run();
    }
}
