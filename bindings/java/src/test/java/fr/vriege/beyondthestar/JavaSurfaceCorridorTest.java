package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.engine.SurfaceNavigationConfig;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.query.corridor.NavigationCorridor;
import java.util.Arrays;
import java.util.List;

/** Surface geometry must survive native Engine routing, ABI marshalling and owner destruction. */
final class JavaSurfaceCorridorTest {
    private JavaSurfaceCorridorTest() {}

    static void run() {
        var geometry = new TriangleMesh(new float[] {
            0, 0, 0, 2, 0, 0, 2, 2, 0,
            0, 0, 0, 2, 2, 0, 0, 2, 0,
            0, 2, 0, 2, 2, 0, 2, 2, 2,
            0, 2, 0, 2, 2, 2, 0, 2, 2,
            0, 2, 2, 2, 2, 2, 2, 0, 2,
            0, 2, 2, 2, 0, 2, 0, 0, 2
        });
        NavigationCorridor retained = null;
        try {
            float[] captured;
            try (var engine = BeyondTheStars.loadDefault().createNavigationEngine()) {
                engine.buildSurface(geometry, SurfaceNavigationConfig.defaults());
                // Surface is still point-support only; this test must not claim body clearance.
                var profile = AgentProfile.defaults().withDomains(List.of(NavigationDomains.SURFACE));
                try (var agent = engine.createAgent(profile, MovementControllerConfig.defaults())) {
                    agent.navigate(new Vec3(0.5F, 0.5F, 0), new Vec3(1.5F, 0.5F, 2));
                    try (var path = agent.route()) {
                        require(path.corridorCount() == 1, "Engine must retain the Surface triangle strip");
                        retained = path.corridor(0);
                        var info = retained.info();
                        require(
                                info.domain() == NavigationDomains.SURFACE && info.source() != 0,
                                "Surface identity must survive the C/Java ABI");
                        require(
                                info.cellCount() >= 3
                                        && info.cellCount() == info.triangleCount()
                                        && info.vertexCount() == 3 * info.cellCount()
                                        && info.firstPathPoint() == 0
                                        && info.lastPathPoint() == path.pointCount() - 1,
                                "selected Surface cells and point range must be faithful");
                        require(
                                info.bakedAgentRadius() == 0 && info.bakedAgentHeight() == 0,
                                "unbaked Surface geometry must not advertise clearance");
                        captured = retained.vertices(0, Math.toIntExact(info.vertexCount()));
                        double length = 0;
                        for (long i = 1; i < path.pointCount(); ++i) {
                            var a = path.point(i - 1).position();
                            var b = path.point(i).position();
                            length += Math.sqrt(Math.pow(a.x() - b.x(), 2)
                                    + Math.pow(a.y() - b.y(), 2)
                                    + Math.pow(a.z() - b.z(), 2));
                            require(
                                    (Math.abs(a.z()) < 0.0001 && Math.abs(b.z()) < 0.0001)
                                            || (Math.abs(a.y() - 2) < 0.0001 && Math.abs(b.y() - 2) < 0.0001)
                                            || (Math.abs(a.z() - 2) < 0.0001 && Math.abs(b.z() - 2) < 0.0001),
                                    "a Surface segment must not cut across a floor/wall/ceiling fold");
                        }
                        require(
                                Math.abs(length - Math.sqrt(26)) < 0.001,
                                "ABI output must preserve the intrinsic taut route");
                    }
                }
            }
            require(
                    Arrays.equals(captured, retained.vertices(0, captured.length / 3)),
                    "Surface corridor must outlive agent, region and Engine");
        } finally {
            if (retained != null) retained.close();
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
