package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

/** Stateful debounce for sustained movement outside an executable route corridor. */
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
        if (!outside) {
            secondsOutside = 0.0F;
            return false;
        }
        secondsOutside += deltaSeconds;
        return secondsOutside >= timeoutSeconds;
    }

    void reset() {
        secondsOutside = 0.0F;
    }
}
