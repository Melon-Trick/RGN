package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QueryableNavigation;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;

/** One caller exercises actual Ground, Volume and world snapshots through the same contract. */
final class JavaQuerySourceTest {
    private static final Vec3 START = new Vec3(-3, -3, 0);
    private static final Vec3 GOAL = new Vec3(3, 3, 0);

    private JavaQuerySourceTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var bounds = new Bounds3(new Vec3(-4, -4, -1), new Vec3(4, 4, 3));
        QueryableNavigation closed;
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                var world = sdk.createWorld()) {
            check(volume);
            world.addVolume(volume);
            try (var snapshot = world.captureSnapshot()) {
                check(snapshot);
                closed = snapshot;
            }
        }
        try (var ignored = closed.findPath(START, GOAL)) {
            throw new AssertionError("closed source returned " + ignored.pointCount() + " points");
        } catch (IllegalStateException expected) {
            // Source ownership remains enforced through the shared interface.
        }
        rejectsNull(closed);
        if (JavaBindingTestSuite.groundAvailable(sdk)) {
            var floor = new TriangleMesh(new float[] {-4, -4, 0, 4, -4, 0, 4, 4, 0, -4, -4, 0, 4, 4, 0, -4, 4, 0});
            try (var ground = sdk.createGroundNavigation(floor, bounds, GroundNavigationConfig.defaults())) {
                check(ground);
            }
        }
    }

    private static void check(QueryableNavigation source) {
        for (int direction = 0; direction < 2; ++direction) {
            var start = direction == 0 ? START : GOAL;
            var goal = direction == 0 ? GOAL : START;
            try (var path = source.findPath(start, goal, setup -> setup.corridor(128));
                    var corridor = path.corridor(0)) {
                if (path.pointCount() < 2 || corridor.info().cellCount() == 0)
                    throw new AssertionError("shared query omitted its route/corridor");
            }
            try (var path = source.findPath(start, goal)) {
                if (path.pointCount() < 2) throw new AssertionError("default shared query failed");
            }
        }
        rejectsNull(source);
    }

    private static void rejectsNull(QueryableNavigation source) {
        try (var ignored = source.findPath((PathQuery) null)) {
            throw new AssertionError("null request returned " + ignored.pointCount() + " points");
        } catch (NullPointerException expected) {
            // Null query validation precedes native handle access, including for closed sources.
        }
    }
}
