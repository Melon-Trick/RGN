package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.query.PathData;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.corridor.CorridorGeometry;
import fr.vriege.beyondthestar.navigation.query.corridor.NavigationCorridorCell;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import java.util.List;

final class JavaPathDataTest {
    private JavaPathDataTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var snapshot = new PathData.Snapshot(
                NavigationDomains.GROUND,
                23,
                31,
                7,
                9,
                0.4F,
                1.8F,
                0.2F,
                CorridorGeometry.SURFACE,
                List.of(Vec3.ZERO, new Vec3(4, 0, 0), new Vec3(0, 4, 0)),
                List.of(new PathData.Triangle(0, 1, 2)),
                List.of(new NavigationCorridorCell(42, 0, 3, 3, 0, 1, false)));
        var summary = new PathData.Summary(
                3, 4, 1, 2, 5, 6, 7, 8, true, new PathData.PostProcess(9, 10, 11, 12, 13, 14, 15, true));
        var data = PathData.configure(p -> p.summary(summary)
                .points(List.of(
                        new PathData.Point(
                                Vec3.ZERO,
                                new VoxelCoordinate(1, 2, 3),
                                17,
                                Vec3.FORWARD,
                                Vec3.UP,
                                Float.POSITIVE_INFINITY,
                                0.25F,
                                3,
                                7),
                        new PathData.Point(
                                new Vec3(1, 1, 0),
                                new VoxelCoordinate(4, 5, 6),
                                18,
                                Vec3.UP,
                                Vec3.FORWARD,
                                1,
                                0.5F,
                                2,
                                7)))
                .samples(List.of(new PathData.Sample(Vec3.ZERO, new VoxelCoordinate(1, 2, 3), 2, 17, 7)))
                .volumeRevisions(List.of(new PathData.VolumeRevision(17, 31)))
                .frameRevisions(List.of(new PathData.FrameRevision(7, 9, Vec3.ZERO, Vec3.FORWARD, Vec3.UP)))
                .portals(List.of(new PathData.Portal(17, 18, Vec3.ZERO, new Vec3(1, 1, 0), 0.75F, -1, 1)))
                .spans(List.of(new PathData.Span(snapshot, 0, -1, 0, 1), new PathData.Span(snapshot, 0, 1, 0, 1)))
                .discontinuities(List.of(new PathData.Discontinuity(23, 42, 0, 1))));
        PathData captured;
        try (var path = sdk.createPath(data)) {
            captured = path.data();
        }
        check(captured.equals(data), "complete Java round trip");
        check(captured.spans().get(0).snapshot() == captured.spans().get(1).snapshot(), "shared snapshot identity");
        try (var path = sdk.createPath(captured)) {
            check(path.data().equals(data), "capture survives source close");
        }
        try (var empty = sdk.createPath(p -> p.summary(PathData.Summary.EMPTY))) {
            check(empty.data().points().isEmpty(), "empty builder");
        }
        try (var volume = sdk.createVolume(VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8)), 1));
                var nativePath =
                        volume.findPath(PathQuery.between(new Vec3(1.5F, 1.5F, 1.5F), new Vec3(6.5F, 6.5F, 6.5F)))) {
            var nativeData = nativePath.data();
            try (var clone = sdk.createPath(nativeData)) {
                check(clone.data().equals(nativeData), "native generated path round trip");
            }
        }
        try (var ignored = sdk.createPath(p ->
                p.summary(new PathData.Summary(Float.NaN, 0, 0, -1, 0, 0, 0, 0, false, PathData.PostProcess.EMPTY)))) {
            throw new AssertionError("invalid costs accepted " + ignored.pointCount());
        } catch (NativeException expected) {
            /* Native validator owns semantic admission. */
        }
    }

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
