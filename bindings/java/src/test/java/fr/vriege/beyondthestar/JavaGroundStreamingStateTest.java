package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.engine.GroundStream;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingState;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.concurrent.locks.LockSupport;

/** Exercises live refinement diagnostics through Java, dispatch and the real native stream. */
final class JavaGroundStreamingStateTest {
    private JavaGroundStreamingStateTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var geometry = new TriangleMesh(new float[] {
            1, 1, 0, 9, 9, 0, 1, 9, 0,
            1, 1, 0, 9, 1, 0, 9, 9, 0
        });
        var bounds = new Bounds3(new Vec3(0, 0, -1), new Vec3(16, 16, 3));
        var ground = GroundNavigationConfig.defaults().withMaximumGeneratedLinks(0);
        var direct = new GroundStreamingConfig(16, 0, 1, 4, 10, 40, false);
        var progressive = new GroundStreamingConfig(16, 0, 2, 4, 10, 40, true);
        long oneGenerationBytes;
        long publicationHeadroom;
        try (var engine = sdk.createNavigationEngine()) {
            var stream = engine.buildGroundStream(geometry, bounds, ground, direct);
            var state = stream.state();
            require(
                    state.activeTileCount() == 1
                            && state.coarseTileCount() == 0
                            && state.pendingRefinementCount() == 0
                            && state.refinementStatus() == NativeStatus.SUCCESS,
                    "direct stream state must describe the published detailed tile");
            oneGenerationBytes = engine.runtimeStats().retainedPayloadBytes();
            engine.removeRegion(stream.region());
            publicationHeadroom = 4 * engine.runtimeStats().retainedPayloadBytes();
            require(publicationHeadroom < oneGenerationBytes, "metadata headroom must not admit another generation");
            try {
                stream.state();
                throw new AssertionError("stale stream handle accepted");
            } catch (NativeException expected) {
                require(expected.status() == NativeStatus.INVALID_ARGUMENT, "stale stream must fail explicitly");
            }
            var fixed = engine.buildGround(geometry, bounds, ground);
            try {
                engine.groundStreamState(fixed);
                throw new AssertionError("fixed Ground region accepted as a stream");
            } catch (NativeException expected) {
                require(expected.status() == NativeStatus.INVALID_ARGUMENT, "wrong region kind must fail explicitly");
            }
        }
        try (var engine = sdk.createNavigationEngine(
                NavigationEngineConfig.defaults().withMaximumRetainedBytes(oneGenerationBytes + publicationHeadroom))) {
            // One generation fits; retaining the coarse mesh while admitting fine data cannot.
            var stream = engine.buildGroundStream(geometry, bounds, ground, progressive);
            var state = awaitRefinement(stream);
            require(
                    state.activeTileCount() == 1
                            && state.coarseTileCount() == 1
                            && state.refinementStatus() == NativeStatus.BUDGET_EXCEEDED,
                    "coarse publication success must not hide native refinement budget failure");
            require(state.revision() == stream.lastUpdate().revision(), "failed refinement must preserve revision");
        }
        try (var engine = sdk.createNavigationEngine()) {
            var stream = engine.buildGroundStream(geometry, bounds, ground, progressive);
            var state = awaitRefinement(stream);
            require(
                    state.activeTileCount() == 1
                            && state.coarseTileCount() == 0
                            && state.refinementStatus() == NativeStatus.SUCCESS,
                    "live state must observe completed refinement without resubmitting geometry");
            require(
                    state.revision() > stream.lastUpdate().revision(),
                    "successful refinement must expose a new publication revision through the ABI");
        }
    }

    private static GroundStreamingState awaitRefinement(GroundStream stream) {
        long deadline = System.nanoTime() + 10_000_000_000L;
        GroundStreamingState state = stream.state();
        while (state.pendingRefinementCount() != 0 && System.nanoTime() < deadline) {
            LockSupport.parkNanos(1_000_000L);
            state = stream.state();
        }
        require(state.pendingRefinementCount() == 0, "refinement did not finish before the test deadline");
        return state;
    }

    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
