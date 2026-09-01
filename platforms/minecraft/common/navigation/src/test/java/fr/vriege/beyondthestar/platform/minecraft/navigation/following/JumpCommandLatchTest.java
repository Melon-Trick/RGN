package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

import org.junit.jupiter.api.Test;

final class JumpCommandLatchTest {
    @Test
    void preservesTheCommandUntilMinecraftObservesTakeoff() {
        JumpCommandLatch latch = new JumpCommandLatch();

        assertTrue(latch.update(true, true, 0.05));
        assertTrue(latch.update(false, true, 0.05));
        assertFalse(latch.update(false, false, 0.05));
        assertFalse(latch.update(false, true, 0.05));
    }

    @Test
    void abandonsAnImpossibleJumpAfterABoundedDelay() {
        JumpCommandLatch latch = new JumpCommandLatch();

        assertTrue(latch.update(true, true, 0.05));
        assertFalse(latch.update(false, true, 0.31));
    }
}
