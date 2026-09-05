package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.corridor.NavigationCorridor;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.Arrays;

/** Real ABI tests for selected topology, paged copies and independence from debug/provider lifetime. */
final class JavaCorridorTest {
    private JavaCorridorTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var geometry = new TriangleMesh(new float[] {
            -4, -4, 0, 4, 4, 0, -4, 4, 0,
            -4, -4, 0, 4, -4, 0, 4, 4, 0
        });
        var bounds = new Bounds3(new Vec3(-4, -4, -1), new Vec3(4, 4, 2));
        NavigationCorridor retained = null;
        try {
            float[] captured;
            long source;
            try (var ground = sdk.createGroundNavigation(geometry, bounds, GroundNavigationConfig.defaults());
                    var path = ground.findPath(PathQuery.between(new Vec3(-3, -3, 0), new Vec3(3, 3, 0)))) {
                require(path.corridorCount() == 1, "Ground query must expose selected topology");
                retained = path.corridor(0);
                var info = retained.info();
                source = info.source();
                require(
                        source != 0 && info.cellCount() > 0 && info.vertexCount() >= 3 && info.triangleCount() > 0,
                        "corridor metadata must describe real selected cells");
                require(
                        info.firstPathPoint() == 0 && info.lastPathPoint() == path.pointCount() - 1,
                        "corridor span indices must address the capturing path");
                captured = retained.vertices(0, Math.toIntExact(info.vertexCount()));
                float[] single = retained.vertices(1, 1);
                require(
                        Arrays.equals(single, Arrays.copyOfRange(captured, 3, 6)),
                        "paged vertex offsets must use vertex units, not scalar or byte units");
                long[] triangles = retained.triangles(0, Math.toIntExact(info.triangleCount()));
                for (long vertex : triangles) {
                    require(
                            vertex >= 0 && vertex < info.vertexCount(),
                            "triangle index must address snapshot vertices");
                }
                var cells = retained.cells(0, Math.toIntExact(info.cellCount()));
                require(
                        cells.getFirst().firstVertex() == 0
                                && cells.getFirst().firstTriangle() == 0
                                && !cells.getFirst().transition()
                                && cells.getFirst().boundaryVertexCount() >= 3,
                        "bulk cell layout must preserve boundaries and transition flags");
                require(retained.vertices(info.vertexCount(), 0).length == 0, "empty page at the end must be valid");
                try {
                    retained.vertices(info.vertexCount(), 1);
                    throw new AssertionError("out-of-range page accepted");
                } catch (NativeException expected) {
                    require(expected.status() == NativeStatus.INVALID_ARGUMENT, "bad page must be explicit");
                }
                try (var another = ground.findPath(PathQuery.between(new Vec3(3, -3, 0), new Vec3(-3, 3, 0)))) {
                    require(another.pointCount() >= 2, "replacement debug query must run");
                    ground.debugSnapshot();
                    require(
                            Arrays.equals(captured, retained.vertices(0, Math.toIntExact(info.vertexCount()))),
                            "later debug queries must not mutate selected topology");
                }
            }
            require(
                    retained.info().source() == source
                            && Arrays.equals(captured, retained.vertices(0, captured.length / 3)),
                    "corridor must survive destruction of path and provider");
            retained.close();
            try {
                retained.info();
                throw new AssertionError("closed corridor accepted");
            } catch (IllegalStateException expected) {
                // Resource ownership must reject access before a native call.
            }
        } finally {
            if (retained != null) {
                retained.close();
            }
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
