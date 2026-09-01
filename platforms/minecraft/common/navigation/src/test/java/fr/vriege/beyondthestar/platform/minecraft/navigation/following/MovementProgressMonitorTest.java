package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

import org.junit.jupiter.api.Test;

final class MovementProgressMonitorTest {
    @Test
    void reportsOnlyContinuousLackOfProgress() {
        MovementProgressMonitor monitor = new MovementProgressMonitor(0.1F, 1.0F);

        assertFalse(monitor.observe(8.0F, 1L, 0.25F));
        assertFalse(monitor.observe(7.85F, 1L, 0.25F));
        assertFalse(monitor.observe(7.8F, 1L, 0.5F));
        assertFalse(monitor.observe(7.8F, 2L, 0.75F));
        assertFalse(monitor.observe(7.8F, 2L, 0.5F));
        assertTrue(monitor.observe(7.8F, 2L, 0.5F));
    }

    @Test
    void resetStartsAnIndependentRouteObservation() {
        MovementProgressMonitor monitor = new MovementProgressMonitor(0.1F, 0.5F);
        assertFalse(monitor.observe(2.0F, 0L, 0.25F));
        assertTrue(monitor.observe(2.0F, 0L, 0.5F));

        monitor.reset();

        assertFalse(monitor.observe(2.0F, 0L, 0.5F));
    }

    @Test
    void accumulatesSmallDistanceImprovements() {
        MovementProgressMonitor monitor = new MovementProgressMonitor(0.1F, 0.5F);

        assertFalse(monitor.observe(2.0F, 0L, 0.25F));
        assertFalse(monitor.observe(1.94F, 0L, 0.25F));
        assertFalse(monitor.observe(1.88F, 0L, 0.25F));
        assertFalse(monitor.observe(1.88F, 0L, 0.25F));
        assertTrue(monitor.observe(1.88F, 0L, 0.25F));
    }
}
