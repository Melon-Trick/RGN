package fr.vriege.beyondthestar.platform.minecraft.movement.primitive;

/** Host-physics limits used to compile geometric route edges into executable primitives. */
public record MovementPhysics(
        double maximumStepHeight,
        double maximumJumpRise,
        double maximumJumpDistance,
        double maximumFallDistance,
        double verticalTolerance,
        double corridorTolerance) {
    public MovementPhysics {
        requireNonnegative(maximumStepHeight, "maximumStepHeight");
        requireNonnegative(maximumJumpRise, "maximumJumpRise");
        requireNonnegative(maximumJumpDistance, "maximumJumpDistance");
        requireNonnegative(maximumFallDistance, "maximumFallDistance");
        requireNonnegative(verticalTolerance, "verticalTolerance");
        requireNonnegative(corridorTolerance, "corridorTolerance");
        if (maximumJumpRise < maximumStepHeight) {
            throw new IllegalArgumentException("maximumJumpRise must cover maximumStepHeight");
        }
    }

    /** Returns limits matching a vanilla standing player while leaving physics to Minecraft. */
    public static MovementPhysics vanillaPlayer() {
        return new MovementPhysics(0.6, 1.25, 1.5, 3.0, 0.08, 0.65);
    }

    private static void requireNonnegative(double value, String name) {
        if (!Double.isFinite(value) || value < 0.0) {
            throw new IllegalArgumentException(name + " must be finite and nonnegative");
        }
    }
}
