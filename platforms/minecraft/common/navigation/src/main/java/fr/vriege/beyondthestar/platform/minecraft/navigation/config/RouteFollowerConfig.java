package fr.vriege.beyondthestar.platform.minecraft.navigation.config;

public record RouteFollowerConfig(float sprintThreshold) {
    public RouteFollowerConfig {
        if (!Float.isFinite(sprintThreshold) || sprintThreshold < 0.0F || sprintThreshold > 1.0F) {
            throw new IllegalArgumentException("sprintThreshold must be between zero and one");
        }
    }

    public static RouteFollowerConfig defaults() {
        return new RouteFollowerConfig(0.8F);
    }
}
