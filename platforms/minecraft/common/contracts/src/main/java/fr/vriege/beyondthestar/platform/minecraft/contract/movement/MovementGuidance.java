package fr.vriege.beyondthestar.platform.minecraft.contract.movement;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;

/** One tick of observable path-following state produced before host input projection. */
public record MovementGuidance(
        WorldVector nativeTarget,
        WorldVector executionTarget,
        WorldVector routeProjection,
        double crossTrackError,
        long pathPointIndex,
        int segmentIndex,
        MovementMode mode,
        boolean jump,
        boolean corridorExceeded,
        boolean projectionKnown) {
    /** Legacy observations with an actual measured projection. Unknown projections are never drawn. */
    public MovementGuidance(
            WorldVector nativeTarget,
            WorldVector executionTarget,
            WorldVector routeProjection,
            double crossTrackError,
            long pathPointIndex,
            int segmentIndex,
            MovementMode mode,
            boolean jump,
            boolean corridorExceeded) {
        this(
                nativeTarget,
                executionTarget,
                routeProjection,
                crossTrackError,
                pathPointIndex,
                segmentIndex,
                mode,
                jump,
                corridorExceeded,
                true);
    }

    public MovementGuidance {
        Objects.requireNonNull(nativeTarget, "nativeTarget");
        Objects.requireNonNull(executionTarget, "executionTarget");
        Objects.requireNonNull(routeProjection, "routeProjection");
        Objects.requireNonNull(mode, "mode");
        if (!Double.isFinite(crossTrackError) || crossTrackError < 0.0) {
            throw new IllegalArgumentException("crossTrackError must be finite and nonnegative");
        }
        if (pathPointIndex < 0L || segmentIndex < 0) {
            throw new IllegalArgumentException("path indices must not be negative");
        }
    }
}
