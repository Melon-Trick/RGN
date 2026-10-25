package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.TriangleMesh;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.ground.GroundNavigationConfig;
import fr.vriege.rgn.navigation.ground.GroundRegionPartitioning;
import fr.vriege.rgn.navigation.query.PathQuery;
import fr.vriege.rgn.runtime.NativeException;
import fr.vriege.rgn.runtime.NativeStatus;

/** Exact output occupancy is success; missing required crossings/surface samples remains a refusal. */
final class JavaGroundStraightCapacityTest {
    private JavaGroundStraightCapacityTest() {}

    static void run() {
        var sdk = RGN.loadDefault();
        int exact = 0, refused = 0;
        for (var partition : GroundRegionPartitioning.values()) {
            var base = GroundNavigationConfig.defaults().withRegionPartitioning(partition);
            for (float scale : new float[] {1, 4}) {
                float x = -17 * scale, y = 31 * scale, z = 5 * scale;
                var floor = new TriangleMesh(new float[] {
                    x,
                    y,
                    z,
                    x + 24 * scale,
                    y + 16 * scale,
                    z,
                    x,
                    y + 16 * scale,
                    z,
                    x,
                    y,
                    z,
                    x + 24 * scale,
                    y,
                    z,
                    x + 24 * scale,
                    y + 16 * scale,
                    z
                });
                var bounds = new Bounds3(
                        new Vec3(x, y, z - 2 * scale), new Vec3(x + 24 * scale, y + 16 * scale, z + 6 * scale));
                var start = new Vec3(x + 3 * scale, y + 3 * scale, z);
                var longGoal = new Vec3(x + 21 * scale, y + 13 * scale, z);
                for (int vertices : new int[] {6, 3}) {
                    var config = JavaGroundConfigFixture.configuration(
                            base,
                            scale,
                            0,
                            base.maximumEdgeError(),
                            base.maximumWalkableSlopeDegrees(),
                            vertices,
                            2,
                            JavaGroundConfigFixture.Constructor.COMPLETE);
                    try (var ground = sdk.createGroundNavigation(floor, bounds, config)) {
                        if (vertices == 6) {
                            for (float fraction : new float[] {.25F, 1.F / 16.F, 1.F / 32.F}) {
                                var shortGoal = new Vec3(start.x() + base.cellSize() * scale * fraction, start.y(), z);
                                try (var forward = ground.findPath(PathQuery.between(start, shortGoal));
                                        var reverse = ground.findPath(PathQuery.between(shortGoal, start))) {
                                    if (forward.pointCount() != 2 || reverse.pointCount() != 2)
                                        throw new AssertionError("exact-capacity route must retain both endpoints");
                                    var end = forward.point(1).position();
                                    var returned = reverse.point(1).position();
                                    if (end.x() != shortGoal.x()
                                            || end.y() != shortGoal.y()
                                            || returned.x() != start.x()
                                            || returned.y() != start.y())
                                        throw new AssertionError(
                                                "interior sampling must not discard a funnel endpoint");
                                    exact += 2;
                                }
                            }
                        }
                        for (boolean reverse : new boolean[] {false, true}) {
                            try (var path = ground.findPath(
                                    reverse
                                            ? PathQuery.between(longGoal, start)
                                            : PathQuery.between(start, longGoal))) {
                                throw new AssertionError("required output was skipped: " + path.pointCount());
                            } catch (NativeException failure) {
                                if (failure.status() != NativeStatus.BUDGET_EXCEEDED)
                                    throw new AssertionError("genuine output refusal changed category", failure);
                                ++refused;
                            }
                        }
                    }
                }
            }
        }
        System.out.println(
                "Ground straight capacity FFM: " + exact + " exact routes, " + refused + " genuine refusals");
    }
}
