package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.engine.GroundLodBuildException;
import fr.vriege.beyondthestar.navigation.engine.GroundLodBuildStage;
import fr.vriege.beyondthestar.navigation.engine.GroundLodLevel;
import fr.vriege.beyondthestar.navigation.engine.GroundLodPolicy;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingConfig;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.List;

/** Uses the public facade and real native batch: Java never compensates individual levels. */
final class JavaGroundLodTest {
    private JavaGroundLodTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var geometry = new TriangleMesh(new float[] {0, 0, 0, 32, 32, 0, 0, 32, 0, 0, 0, 0, 32, 0, 0, 32, 32, 0});
        var bounds = new Bounds3(new Vec3(0, 0, -1), new Vec3(32, 32, 3));
        var ground = GroundNavigationConfig.defaults().withMaximumGeneratedLinks(0);
        var stream = new GroundStreamingConfig(32, 0, 1, 1, 2, 8, false);
        var level = new GroundLodLevel(ground, stream, GroundLodPolicy.defaults());
        long oneGeneration;
        try (var engine = sdk.createNavigationEngine()) {
            var first = engine.buildGroundStream(geometry, bounds, ground, stream);
            oneGeneration = engine.runtimeStats().retainedPayloadBytes();
            long revision = first.state().revision();
            long before = engine.runtimeStats().retainedPayloadBytes();
            var tooManyTiles = new GroundLodLevel(
                    ground, new GroundStreamingConfig(16, 0, 1, 1, 2, 8, false), GroundLodPolicy.defaults());
            try {
                engine.geometry().groundLod(geometry, bounds, List.of(level, tooManyTiles));
                throw new AssertionError("second-level rejection must reject the whole batch");
            } catch (GroundLodBuildException failure) {
                check(
                        failure.status() == NativeStatus.BUDGET_EXCEEDED
                                && failure.stage() == GroundLodBuildStage.BUILD
                                && failure.failedLevel().orElseThrow() == 1
                                && failure.inputTriangleCount() == 2
                                && failure.attemptedUpdates().size() == 2,
                        "native failure phase and level must survive FFM");
                check(
                        failure.attemptedUpdates().getFirst().activeTileCount() == 1,
                        "attempted diagnostics must retain the successful private first build");
            }
            check(
                    engine.runtimeStats().retainedPayloadBytes() == before
                            && first.state().revision() == revision,
                    "failed batch must preserve the existing region and release private builds");
            var captureLimit = new GroundLodLevel(
                    ground, new GroundStreamingConfig(32, 0, 1, 1, 1, 8, false), GroundLodPolicy.defaults());
            try {
                engine.geometry().groundLod(geometry, bounds, List.of(level, captureLimit));
                throw new AssertionError("shared capture must obey the lowest input limit");
            } catch (GroundLodBuildException failure) {
                check(
                        failure.stage() == GroundLodBuildStage.CAPTURE
                                && failure.failedLevel().isEmpty()
                                && failure.attemptedUpdates().isEmpty()
                                && failure.inputTriangleCount() == 2,
                        "global capture refusal must not invent a failed level");
            }
            var built = engine.geometry().groundLod(geometry, bounds, List.of(level, level));
            check(built.size() == 2, "valid retry must publish every requested level");
            for (var result : built) {
                check(
                        result.state().activeTileCount() == 1
                                && result.lastUpdate().inputTriangleCount() == 2,
                        "each successful stream needs faithful native telemetry");
                engine.removeRegion(result.region());
            }
            check(first.state().revision() == revision, "removing new levels must preserve the old stream");
        }
        for (long extra = 0; extra <= 1024; extra += 32) {
            try (var engine = sdk.createNavigationEngine(
                    NavigationEngineConfig.defaults().withMaximumRetainedBytes(oneGeneration + extra))) {
                long before = engine.runtimeStats().retainedPayloadBytes();
                try {
                    engine.geometry().groundLod(geometry, bounds, List.of(level, level));
                    throw new AssertionError("two baked generations bypassed a one-generation quota");
                } catch (GroundLodBuildException failure) {
                    check(
                            failure.status() == NativeStatus.BUDGET_EXCEEDED,
                            "quota failure must remain a recoverable typed native error");
                    check(
                            engine.runtimeStats().retainedPayloadBytes() == before,
                            "memory-pressure failure must leave no registered LOD or bake");
                }
            }
        }
    }

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
