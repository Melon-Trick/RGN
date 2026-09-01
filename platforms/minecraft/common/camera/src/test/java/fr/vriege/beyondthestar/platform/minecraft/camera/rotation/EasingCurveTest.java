package fr.vriege.beyondthestar.platform.minecraft.camera.rotation;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import org.junit.jupiter.api.Test;

final class EasingCurveTest {
    @Test
    void everyCurveHasExactFiniteEndpoints() {
        for (EasingCurve curve : EasingCurve.values()) {
            assertEquals(0.0, curve.apply(0.0), 1.0E-12, curve.name());
            assertEquals(1.0, curve.apply(1.0), 1.0E-12, curve.name());
            for (int sample = 0; sample <= 100; sample++) {
                assertTrue(Double.isFinite(curve.apply(sample / 100.0)), curve.name());
            }
        }
    }

    @Test
    void clampsTimeWithoutRemovingIntentionalCurveOvershoot() {
        assertEquals(0.0, EasingCurve.LINEAR.apply(-2.0));
        assertEquals(1.0, EasingCurve.LINEAR.apply(3.0));
        assertTrue(EasingCurve.BACK_OUT.apply(0.8) > 1.0);
        assertTrue(EasingCurve.ELASTIC_OUT.apply(0.2) > 1.0);
    }
}
