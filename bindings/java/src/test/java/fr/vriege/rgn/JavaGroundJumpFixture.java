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
import fr.vriege.rgn.navigation.engine.NavigationGroundSetup;
import fr.vriege.rgn.navigation.engine.NavigationRegion;
import fr.vriege.rgn.navigation.engine.NavigationTransitionMotion;
import fr.vriege.rgn.navigation.engine.actions.NavigationActionPolicy;
import fr.vriege.rgn.navigation.engine.actions.NavigationActionTarget;
import fr.vriege.rgn.navigation.engine.actions.PendingNavigationAction;
import fr.vriege.rgn.navigation.movement.MovementControllerConfig;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.navigation.movement.MovementSupport;
import fr.vriege.rgn.runtime.NativeException;
import fr.vriege.rgn.runtime.NativeStatus;
import java.util.List;
import java.util.function.IntConsumer;

/** Public-port host simulation shared by legacy and composed Ground journeys. */
final class JavaGroundJumpFixture {
    static final float TICK = .03125F;

    private JavaGroundJumpFixture() {}

    static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    record Scene(float scale, float offset, boolean rotated, boolean reverse) {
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

        Bounds3 bounds() {
            return new Bounds3(point(-5, -3, -1), point(5, 3, 3));
        }

        NavigationGroundSetup configure(NavigationGroundSetup c) {
            return c.cellSize(.25F * scale)
                    .cellHeight(.1F * scale)
                    .agentRadius(.2F * scale)
                    .agentHeight(scale)
                    .minimumRegionSize(1)
                    .mergedRegionSize(2)
                    .maximumGeneratedLinks(64)
                    .maximumClimb(.6F * scale)
                    .maximumJumpRise(1.25F * scale)
                    .maximumJumpDistance(4 * scale)
                    .maximumFallDistance(3 * scale);
        }

        NavigationRegion publish(NavigationEngine engine) {
            return engine.geometry().ground(geometry(), bounds(), this::configure);
        }
    }

    static MovementState resting(Vec3 p, MovementSupport support) {
        return new MovementState(p, Vec3.ZERO, Vec3.ZERO, Vec3.FORWARD, Vec3.UP, support);
    }

    static MovementState integrate(MovementState state, NavigationEngineFrame frame) {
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

    static void rejected(Runnable operation) {
        try {
            operation.run();
            throw new AssertionError("stale or consumed acknowledgement accepted");
        } catch (NativeException expected) {
            check(expected.status() == NativeStatus.INVALID_ARGUMENT, "typed acknowledgement refusal");
        }
    }

    static MovementState fly(
            RGN sdk, NavigationEngineAgent agent, PendingNavigationAction action, MovementState observed, Scene scene) {
        return flyUntil(sdk, agent, action, observed, scene, 32, frame -> {});
    }

    static MovementState flyUntil(
            RGN sdk,
            NavigationEngineAgent agent,
            PendingNavigationAction action,
            MovementState observed,
            Scene scene,
            int lastFrame,
            IntConsumer observer) {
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
            for (int n = 1; n <= lastFrame; ++n) {
                observer.accept(n);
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

    static void finish(NavigationEngineAgent agent, MovementState observed, Vec3 arrival, float radius) {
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

    static final class Journey implements AutoCloseable {
        final Scene scene;
        final NavigationEngine engine;
        final NavigationEngineAgent agent;
        final NavigationRegion region;
        final Vec3 goal, arrival;
        MovementState state;

        Journey(RGN sdk, Scene scene) {
            this.scene = scene;
            engine = sdk.createNavigationEngine();
            try {
                agent = engine.agent(c -> c.actions(List.of(NavigationActions.GROUND_LINK))
                        .radius(.15F * scene.scale)
                        .height(scene.scale)
                        .speed(2 * scene.scale)
                        .acceleration(8 * scene.scale)
                        .deceleration(8 * scene.scale)
                        .jerk(40 * scene.scale)
                        .movement(scene.tracking()));
                region = scene.publish(engine);
                engine.actions()
                        .register(
                                NavigationActionTarget.DOMAIN,
                                NavigationDomains.GROUND,
                                new NavigationActionPolicy(1, 4).withLandingSupport(true));
                goal = scene.point(scene.reverse ? -3 : 3, 0, 0);
                agent.navigate(scene.point(scene.reverse ? 3 : -3, 0, 0), goal);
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
            } catch (RuntimeException | Error failure) {
                engine.close();
                throw failure;
            }
        }

        PendingNavigationAction approach() {
            for (int n = 0; n < 2048; ++n) {
                var pending = agent.pendingAction();
                if (pending.isPresent()) return pending.orElseThrow();
                state = integrate(state, agent.update(state, TICK));
            }
            throw new AssertionError("Java generated action never dispatched");
        }

        @Override
        public void close() {
            agent.close();
            engine.close();
        }
    }
}
