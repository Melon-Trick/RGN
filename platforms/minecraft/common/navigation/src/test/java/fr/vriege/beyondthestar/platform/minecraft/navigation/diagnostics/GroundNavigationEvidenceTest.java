package fr.vriege.beyondthestar.platform.minecraft.navigation.diagnostics;

import static org.junit.jupiter.api.Assertions.assertEquals;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.ground.GroundBuildTimings;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationInfo;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationProjectionOutcome;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationQueryDiagnostics;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import org.junit.jupiter.api.Test;

final class GroundNavigationEvidenceTest {
    @Test
    void separatesNearbyInputFromUpwardWalkableCandidates() {
        float[] triangles = {
            0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 1.0F,
            0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F, 1.0F, 1.0F
        };
        GroundNavigationInfo info = new GroundNavigationInfo(
                new Bounds3(new Vec3(-4.0F, -4.0F, -1.0F), new Vec3(4.0F, 4.0F, 2.0F)),
                10,
                10,
                2L,
                1L,
                4L,
                3L,
                0L,
                new GroundBuildTimings(0L, 0L, 0L, 0L, 0L, 0L, 0L, 0L, 0L));
        WorldVector start = new WorldVector(0.5, 0.0, 0.5);

        NavigationQueryDiagnostics diagnostics = GroundNavigationEvidence.collect(
                        triangles, start, GroundNavigationConfig.defaults(), info)
                .diagnostics(8L, start, new WorldVector(3.0, 0.0, 3.0), NavigationProjectionOutcome.START_REJECTED);

        assertEquals(2, diagnostics.nearbyTriangleCount());
        assertEquals(1, diagnostics.nearbyWalkableTriangleCount());
        assertEquals(9, diagnostics.sampledWalkableTriangles().length);
        assertEquals(3L, diagnostics.polygonCount());
    }
}
