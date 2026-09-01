package fr.vriege.beyondthestar.platform.minecraft.navigation.config;

public record RouteFollowerConfig(
        float sprintThreshold,
        float minimumProgressDistance,
        float stuckTimeoutSeconds,
        float corridorExitTimeoutSeconds) {
    public RouteFollowerConfig {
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

    public static RouteFollowerConfig defaults() {
        return new RouteFollowerConfig(0.8F, 0.1F, 1.25F, 0.75F);
    }
}
