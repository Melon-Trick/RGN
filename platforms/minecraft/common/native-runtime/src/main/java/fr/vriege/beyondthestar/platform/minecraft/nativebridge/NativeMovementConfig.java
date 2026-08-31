package fr.vriege.beyondthestar.platform.minecraft.nativebridge;

public record NativeMovementConfig(
        float sprintThreshold,
        float minimumProgressDistance,
        float stuckTimeoutSeconds,
        float corridorExitTimeoutSeconds) {
    public NativeMovementConfig {
        if (!Float.isFinite(sprintThreshold) || sprintThreshold < 0.0F || sprintThreshold > 1.0F) {
            throw new IllegalArgumentException("sprintThreshold must be between zero and one");
        }
        if (!Float.isFinite(minimumProgressDistance) || !(minimumProgressDistance > 0.0F)) {
            throw new IllegalArgumentException("minimumProgressDistance must be positive");
        }
        if (!Float.isFinite(stuckTimeoutSeconds) || !(stuckTimeoutSeconds > 0.0F)) {
            throw new IllegalArgumentException("stuckTimeoutSeconds must be positive");
        }
        if (!Float.isFinite(corridorExitTimeoutSeconds) || !(corridorExitTimeoutSeconds > 0.0F)) {
            throw new IllegalArgumentException("corridorExitTimeoutSeconds must be positive");
        }
    }

    public static NativeMovementConfig defaults() {
        return new NativeMovementConfig(0.8F, 0.1F, 1.25F, 0.75F);
    }
}
