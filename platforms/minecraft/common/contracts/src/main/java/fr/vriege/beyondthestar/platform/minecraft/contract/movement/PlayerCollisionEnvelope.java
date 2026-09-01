package fr.vriege.beyondthestar.platform.minecraft.contract.movement;

/** Physical space occupied by a host-controlled player. */
public record PlayerCollisionEnvelope(double radius, double height) {
    public PlayerCollisionEnvelope {
        requirePositive(radius, "radius");
        requirePositive(height, "height");
    }

    /** Returns the standing collision envelope used by an unmodified vanilla player. */
    public static PlayerCollisionEnvelope vanilla() {
        return new PlayerCollisionEnvelope(0.3, 1.8);
    }

    private static void requirePositive(double value, String name) {
        if (!Double.isFinite(value) || value <= 0.0) {
            throw new IllegalArgumentException(name + " must be finite and positive");
        }
    }
}
