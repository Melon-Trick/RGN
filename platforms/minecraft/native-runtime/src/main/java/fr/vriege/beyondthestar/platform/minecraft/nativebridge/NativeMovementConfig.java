package fr.vriege.beyondthestar.platform.minecraft.nativebridge;

/** Host policy applied after the native follower has produced a kinematic command. */
public record NativeMovementConfig(float sprintThreshold) {
    public NativeMovementConfig {
        if (!Float.isFinite(sprintThreshold)
            || sprintThreshold < 0.0F
            || sprintThreshold > 1.0F) {
            throw new IllegalArgumentException("sprintThreshold must be between zero and one");
        }
    }

    public static NativeMovementConfig defaults() {
        return new NativeMovementConfig(0.8F);
    }
}
