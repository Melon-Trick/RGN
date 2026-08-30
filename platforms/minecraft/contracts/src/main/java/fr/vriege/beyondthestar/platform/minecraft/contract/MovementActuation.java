package fr.vriege.beyondthestar.platform.minecraft.contract;

/** Local movement axes ready for the platform input layer. Positive strafe means right. */
public record MovementActuation(
    float forward,
    float strafe,
    boolean jump,
    boolean sprint,
    boolean crouch,
    boolean active
) {
    public MovementActuation {
        requireAxis(forward, "forward");
        requireAxis(strafe, "strafe");
    }

    public static MovementActuation idle() {
        return new MovementActuation(0.0F, 0.0F, false, false, false, false);
    }

    private static void requireAxis(float value, String name) {
        if (!Float.isFinite(value) || value < -1.0F || value > 1.0F) {
            throw new IllegalArgumentException(name + " must be between minus one and one");
        }
    }
}
