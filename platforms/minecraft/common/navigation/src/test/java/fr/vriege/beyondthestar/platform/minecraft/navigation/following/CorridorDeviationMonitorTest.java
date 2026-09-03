package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

import org.junit.jupiter.api.Test;

final class CorridorDeviationMonitorTest {
    @Test
    void requiresAContinuousExcursionBeforeRecovery() {
        CorridorDeviationMonitor monitor = new CorridorDeviationMonitor(0.75F);

        assertFalse(monitor.observe(true, 0.5F));
        assertFalse(monitor.observe(false, 0.25F));
        assertFalse(monitor.observe(true, 0.5F));
        assertTrue(monitor.observe(true, 0.25F));
    }

    @Test
    void hostTimeDiscontinuityDoesNotCreateAFalseDeviation() {
        CorridorDeviationMonitor monitor = new CorridorDeviationMonitor(0.75F);

        assertFalse(monitor.observe(true, 0.5F));
        assertFalse(monitor.observe(true, 2.0F));
        assertFalse(monitor.observe(true, 0.5F));
        assertTrue(monitor.observe(true, 0.25F));
    }
}
