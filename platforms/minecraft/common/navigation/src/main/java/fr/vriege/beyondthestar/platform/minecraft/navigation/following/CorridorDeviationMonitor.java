package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

/** Minecraft-specific debounce for sustained movement outside an executable primitive corridor. */
final class CorridorDeviationMonitor {
    private final float timeoutSeconds;
    private float secondsOutside;

    CorridorDeviationMonitor(float timeoutSeconds) {
        if (!Float.isFinite(timeoutSeconds) || !(timeoutSeconds > 0.0F)) {
            throw new IllegalArgumentException("timeoutSeconds must be positive");
        }
        this.timeoutSeconds = timeoutSeconds;
    }

    boolean observe(boolean outside, float deltaSeconds) {
        if (!Float.isFinite(deltaSeconds) || !(deltaSeconds > 0.0F)) {
            throw new IllegalArgumentException("deltaSeconds must be positive");
        }
        if (deltaSeconds >= timeoutSeconds) {
            reset();
            return false;
        }
        if (!outside) {
            reset();
            return false;
        }
        secondsOutside += deltaSeconds;
        return secondsOutside >= timeoutSeconds;
    }

    void reset() {
        secondsOutside = 0.0F;
    }
}
