package fr.vriege.beyondthestar.platform.minecraft.navigation.session;

import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import org.junit.jupiter.api.Test;

final class GroundNavigationBuildIdentityTest {
    private static final Bounds3 BOUNDS = new Bounds3(new Vec3(0.0F, 0.0F, 0.0F), new Vec3(2.0F, 2.0F, 2.0F));
    private static final float[] TRIANGLES = {0.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F, 0.0F, 1.0F, 0.0F};

    @Test
    void matchesIdenticalBuildInputs() {
        GroundNavigationBuildIdentity identity =
                GroundNavigationBuildIdentity.capture(TRIANGLES, BOUNDS, GroundNavigationConfig.defaults());
        float[] recaptured = TRIANGLES.clone();

        assertTrue(identity.matches(
                GroundNavigationBuildIdentity.capture(recaptured, BOUNDS, GroundNavigationConfig.defaults()),
                TRIANGLES,
                recaptured));
    }

    @Test
    void rejectsGeometryChangesEvenIfAHashCollisionWereReported() {
        GroundNavigationBuildIdentity identity =
                GroundNavigationBuildIdentity.capture(TRIANGLES, BOUNDS, GroundNavigationConfig.defaults());
        float[] changed = TRIANGLES.clone();
        changed[3] = 1.5F;

        assertFalse(identity.matches(identity, TRIANGLES, changed));
    }

    @Test
    void rejectsBoundsChanges() {
        GroundNavigationBuildIdentity identity =
                GroundNavigationBuildIdentity.capture(TRIANGLES, BOUNDS, GroundNavigationConfig.defaults());
        Bounds3 shifted = new Bounds3(new Vec3(1.0F, 0.0F, 0.0F), new Vec3(3.0F, 2.0F, 2.0F));

        assertFalse(identity.matches(
                GroundNavigationBuildIdentity.capture(TRIANGLES, shifted, GroundNavigationConfig.defaults()),
                TRIANGLES,
                TRIANGLES));
    }
}
