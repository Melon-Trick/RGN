package fr.vriege.beyondthestar.platform.minecraft.testkit;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.PlayerMovementCapabilities;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementPhysics;
import org.junit.jupiter.api.Test;

final class MovementPhysicsTest {
    @Test
    void derivesVanillaJumpAndFallLimitsFromHostAttributes() {
        MovementPhysics physics = MovementPhysics.from(PlayerMovementCapabilities.vanilla());

        assertEquals(0.6, physics.maximumStepHeight(), 1.0E-9);
        assertTrue(physics.maximumJumpRise() > 1.2);
        assertTrue(physics.maximumJumpRise() < 1.3);
        assertEquals(4.2, physics.maximumJumpDistance(), 1.0E-9);
        assertEquals(3.0, physics.maximumFallDistance(), 1.0E-9);
    }

    @Test
    void followsModifiedMovementAttributesInsteadOfVanillaConstants() {
        MovementPhysics vanilla = MovementPhysics.from(PlayerMovementCapabilities.vanilla());
        MovementPhysics modified = MovementPhysics.from(new PlayerMovementCapabilities(1.0, 0.7, 0.08, 0.2, 8.0));

        assertTrue(modified.maximumJumpRise() > vanilla.maximumJumpRise());
        assertEquals(8.4, modified.maximumJumpDistance(), 1.0E-9);
        assertEquals(8.0, modified.maximumFallDistance(), 1.0E-9);
    }
}
