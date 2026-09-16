package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.query.AsyncPathQuery;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.corridor.CorridorGeometry;
import fr.vriege.beyondthestar.navigation.query.corridor.NavigationCorridor;
import fr.vriege.beyondthestar.navigation.scheduler.SchedulerConfig;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.time.Duration;

/** Real volume corridors through synchronous and asynchronous ABI requests. */
final class JavaVolumeCorridorTest {
    private JavaVolumeCorridorTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var start = new Vec3(1.5F, 1.5F, 1.5F);
        var goal = new Vec3(6.5F, 6.5F, 6.5F);
        var request = PathQuery.between(start, goal, setup -> setup.corridor(128));
        require(request.policy().postProcessing().maximumCorridorCells() == 128, "fluent corridor policy");
        NavigationCorridor retained = null;
        try {
            try (var volume = sdk.createVolume(VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8)), 1));
                    var world = sdk.createWorld();
                    var scheduler = sdk.createScheduler(new SchedulerConfig(1, 16))) {
                for (var query :
                        new PathQuery[] {request, PathQuery.between(goal, start, setup -> setup.corridor(128))}) {
                    try (var path = volume.findPath(query);
                            var corridor = path.corridor(0)) {
                        var info = corridor.info();
                        require(
                                info.domain() == NavigationDomains.VOLUME && info.geometry() == CorridorGeometry.VOLUME,
                                "volume semantics lost at ABI boundary");
                        require(
                                info.cellCount() > 1
                                        && info.cellCount() <= 128
                                        && info.vertexCount() == 8 * info.cellCount()
                                        && info.triangleCount() == 12 * info.cellCount(),
                                "closed cell geometry");
                        require(
                                corridor.vertices(0, 1).length == 3
                                        && corridor.cells(0, 1).size() == 1,
                                "bounded cell and vertex reads");
                    }
                }
                try (var legacy = volume.findPath(PathQuery.between(start, goal))) {
                    require(legacy.corridorCount() == 0, "default query must preserve legacy behavior");
                }
                try (var unexpected = volume.findPath(PathQuery.between(start, goal, setup -> setup.corridor(1)))) {
                    throw new AssertionError("exceeded corridor budget published a route: " + unexpected.pointCount());
                } catch (NativeException expected) {
                    require(expected.status() == NativeStatus.BUDGET_EXCEEDED, "wrong admission error");
                }
                world.addVolume(volume);
                try (var snapshot = world.captureSnapshot();
                        var async = scheduler.submit(snapshot, AsyncPathQuery.of(request))) {
                    require(async.await(Duration.ofSeconds(30)), "asynchronous corridor timeout");
                    try (var path = async.result()) {
                        require(path.corridorCount() == 1, "asynchronous request lost corridor options");
                        retained = path.corridor(0);
                    }
                }
            }
            require(
                    retained != null
                            && retained.info().geometry() == CorridorGeometry.VOLUME
                            && retained.vertices(0, 1).length == 3,
                    "capture must outlive all native owners");
        } finally {
            if (retained != null) retained.close();
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
