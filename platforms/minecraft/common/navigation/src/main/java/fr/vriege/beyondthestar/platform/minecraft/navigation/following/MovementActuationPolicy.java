package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

/** Converts semantic movement transitions into host input commands. */
final class MovementActuationPolicy {
    private MovementActuationPolicy() {}

    /** Preserves native curvature braking and then applies the host primitive's physical limit. */
    static float normalizedSpeed(float desiredSpeed, float maximumSpeed, float primitiveMultiplier) {
        if (!(maximumSpeed > 0.0F)) {
            return 0.0F;
        }
        return Math.clamp(desiredSpeed / maximumSpeed, 0.0F, 1.0F) * Math.clamp(primitiveMultiplier, 0.0F, 1.0F);
    }
}
