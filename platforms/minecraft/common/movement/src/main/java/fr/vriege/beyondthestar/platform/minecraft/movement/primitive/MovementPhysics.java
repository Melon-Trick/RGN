package fr.vriege.beyondthestar.platform.minecraft.movement.primitive;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.PlayerMovementCapabilities;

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
        return from(PlayerMovementCapabilities.vanilla());
    }

    /** Derives the executable envelope from the current host attributes. */
    public static MovementPhysics from(PlayerMovementCapabilities capabilities) {
        double jumpRise = Math.max(
                capabilities.stepHeight(), simulatedJumpRise(capabilities.jumpVelocity(), capabilities.gravity()));
        double jumpDistance = capabilities.movementSpeed() * 42.0;
        return new MovementPhysics(
                capabilities.stepHeight(), jumpRise, jumpDistance, capabilities.safeFallDistance(), 0.08, 0.65);
    }

    private static double simulatedJumpRise(double initialVelocity, double gravity) {
        double height = 0.0;
        double velocity = initialVelocity;
        for (int tick = 0; tick < 100 && velocity > 0.0; ++tick) {
            height += velocity;
            velocity = (velocity - gravity) * 0.98;
        }
        return height;
    }

    private static void requireNonnegative(double value, String name) {
        if (!Double.isFinite(value) || value < 0.0) {
            throw new IllegalArgumentException(name + " must be finite and nonnegative");
        }
    }
}
