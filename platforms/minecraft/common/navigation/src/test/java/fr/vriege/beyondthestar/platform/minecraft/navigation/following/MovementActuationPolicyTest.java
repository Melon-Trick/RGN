package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

import static org.junit.jupiter.api.Assertions.assertEquals;

import org.junit.jupiter.api.Test;

final class MovementActuationPolicyTest {
    @Test
    void preservesNativeCornerBrakingBeforeApplyingPrimitiveLimits() {
        assertEquals(0.1F, MovementActuationPolicy.normalizedSpeed(0.8F, 4.0F, 0.5F), 1.0E-6F);
        assertEquals(1.0F, MovementActuationPolicy.normalizedSpeed(8.0F, 4.0F, 1.0F), 1.0E-6F);
        assertEquals(0.0F, MovementActuationPolicy.normalizedSpeed(1.0F, 0.0F, 1.0F), 1.0E-6F);
    }
}
