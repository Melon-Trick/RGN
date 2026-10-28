package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.TriangleMesh;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.internal.NativeAbiLayoutTest;
import fr.vriege.rgn.navigation.engine.NavigationEngine;
import fr.vriege.rgn.navigation.engine.NavigationGroundSetup;
import fr.vriege.rgn.navigation.engine.NavigationRegion;
import fr.vriege.rgn.navigation.ground.GroundNavigationConfig;
import fr.vriege.rgn.navigation.ground.GroundStreamingConfig;
import fr.vriege.rgn.runtime.NativeException;
import fr.vriege.rgn.runtime.NativeStatus;

/** Public FFM parity for native monolithic publication; no navigation algorithm in Java. */
final class JavaGroundReplacementTest {
    private JavaGroundReplacementTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    private record Scene(float scale, float offset, boolean rotated) {
        Vec3 point(float x, float y, float z) {
            return new Vec3(offset + scale * (rotated ? y : x), -offset + scale * (rotated ? x : y), scale * z);
        }

        Bounds3 bounds() {
            return new Bounds3(point(-5, -3, -1), point(5, 3, 3));
        }

        TriangleMesh geometry(boolean split) {
            float[][] ranges = split ? new float[][] {{-4, -1}, {1, 4}} : new float[][] {{-4, 4}};
            float[] vertices = new float[ranges.length * 18];
            int index = 0;
            for (var range : ranges) {
                var a = point(range[0], -2, 0);
                var b = point(range[1], -2, 0);
                var c = point(range[1], 2, 0);
                var d = point(range[0], 2, 0);
                for (var p : rotated ? new Vec3[] {a, c, b, a, d, c} : new Vec3[] {a, b, c, a, c, d}) {
                    vertices[index++] = p.x();
                    vertices[index++] = p.y();
                    vertices[index++] = p.z();
                }
            }
            return new TriangleMesh(vertices);
        }

        void configure(NavigationGroundSetup value) {
            value.cellSize(.25F * scale)
                    .cellHeight(.1F * scale)
                    .agentRadius(.2F * scale)
                    .agentHeight(scale)
                    .minimumRegionSize(1)
                    .mergedRegionSize(2)
                    .maximumGeneratedLinks(64)
                    .maximumJumpDistance(4 * scale)
                    .maximumClimb(.6F * scale)
                    .maximumJumpRise(1.25F * scale)
                    .maximumFallDistance(3 * scale);
        }
    }

    private static void rejected(Runnable operation, NativeStatus status) {
        try {
            operation.run();
            throw new AssertionError("replacement unexpectedly accepted");
        } catch (NativeException expected) {
            check(expected.status() == status, "typed native replacement refusal");
        }
    }

    private static void geometry(NavigationEngine engine, NavigationRegion region, long count) {
        var info = engine.groundInfo(region);
        check(info.triangleCount() == count && info.polygonCount() > 0, "native published geometry");
    }

    private static void exercise(RGN sdk, Scene scene) {
        try (var engine = sdk.createNavigationEngine();
                var foreign = sdk.createNavigationEngine()) {
            var full = scene.geometry(false);
            var split = scene.geometry(true);
            var bounds = scene.bounds();
            var region = engine.geometry().ground(full, bounds, scene::configure);
            var replacement = engine.geometry().replaceGround(region, split, bounds, scene::configure);
            check(
                    region.index() == replacement.index()
                            && region.generation() == replacement.generation()
                            && region.domain() == replacement.domain()
                            && region.bounds().equals(replacement.bounds()),
                    "replacement keeps logical region identity");
            geometry(engine, region, 4);
            engine.geometry().replaceGround(region, full, bounds, scene::configure);
            geometry(engine, region, 2);
            rejected(
                    () -> engine.geometry().replaceGround(region, split, bounds, c -> {
                        scene.configure(c);
                        c.maximumTriangles(1);
                    }),
                    NativeStatus.BUDGET_EXCEEDED);
            geometry(engine, region, 2);
            var changed = new Bounds3(
                    bounds.min(),
                    new Vec3(
                            bounds.max().x() + scene.scale,
                            bounds.max().y(),
                            bounds.max().z()));
            rejected(
                    () -> engine.geometry().replaceGround(region, split, changed, scene::configure),
                    NativeStatus.INVALID_ARGUMENT);
            geometry(engine, region, 2);
            var defaults = GroundStreamingConfig.defaults();
            var stream = engine.geometry().groundStream(full, bounds, c -> {
                scene.configure(c);
                c.streaming(new GroundStreamingConfig(
                        16 * scene.scale,
                        scene.scale,
                        1,
                        defaults.maximumTiles(),
                        defaults.maximumInputTriangles(),
                        defaults.maximumTriangleReferences(),
                        false));
            });
            rejected(
                    () -> engine.geometry().replaceGround(stream.region(), split, bounds, scene::configure),
                    NativeStatus.INVALID_ARGUMENT);
            try {
                foreign.replaceGround(region, split, bounds, GroundNavigationConfig.defaults());
                throw new AssertionError("foreign region admitted");
            } catch (IllegalArgumentException expected) {
                geometry(engine, region, 2);
            }
            engine.removeRegion(region);
            rejected(
                    () -> engine.geometry().replaceGround(region, split, bounds, scene::configure),
                    NativeStatus.INVALID_ARGUMENT);
        }
    }

    static void run() {
        var sdk = RGN.loadDefault();
        for (float scale : new float[] {.5F, 1.F, 2.F})
            for (float offset : new float[] {-32.F, 32.F})
                for (boolean rotated : new boolean[] {false, true}) exercise(sdk, new Scene(scale, offset, rotated));
        System.out.println(
                "java_ground_replacement=12 budget_rollback=12 bounds_refusal=12 stream_refusal=12 stale_and_foreign_refusal=12");
    }

    public static void main(String[] args) {
        NativeAbiLayoutTest.run();
        run();
        JavaGroundJumpJourneyTest.run();
    }
}
