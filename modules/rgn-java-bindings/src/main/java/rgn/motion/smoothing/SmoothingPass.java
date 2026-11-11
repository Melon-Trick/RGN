// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.smoothing;

import java.util.List;
import java.util.Optional;
import rgn.geometry.Vec3;
import rgn.movement.MovementPhase;
import rgn.support.Status;

/**
 * Synchronous capabilities of a native smoothing pass, valid only on the callback's thread.
 * Operations consume the existing grant; retaining this view does not retain its native owner.
 */
public interface SmoothingPass {
    @FunctionalInterface
    public interface Strategy {
        /** Return only work performed outside the pass operations. */
        Result run(SmoothingPass pass, long availableWork);
    }

    public record Result(Status status, long work) {}
    public record
        Info(Status status, long phases, long position, long windowEnd, long attemptsRemaining,
             long availableWork, long maximumScratchBytes, boolean allowReshape) {}
    public record TimedPhase(MovementPhase phase, double begin, double end) {}
    public record PhaseResult(Status status, Optional<TimedPhase> value) {}
    public record Knot(Vec3 position, Vec3 velocity, double time) {}
    public record Trial(Status status, boolean accepted) {}
    /** Realized cubic acceleration allowance in length/time squared. */
    public record
        CurveConstraints(double maximumAccelerationError, boolean zeroBoundaryAcceleration) {}

    /** Explicit bounds for one owned snapshot; wire counts fixed descriptors and copied UTF-8 keys. */
    record InspectionLimits(long maximumPasses, long maximumKeyBytes, long maximumWireBytes) {
        public InspectionLimits {
            if (maximumPasses < 0 || maximumKeyBytes < 0 || maximumWireBytes < 0)
                throw new IllegalArgumentException("Negative smoothing inspection limits");
        }
    }
    record ConfigurationResult(Status status, Optional<PlanSmoothing.Configuration> value,
                               long keyBytes, long wireBytes) {}
    ConfigurationResult configuration(InspectionLimits limits);
    Info inspect();
    PhaseResult phase(long index);
    Status keep();
    /** Try replacing the run from the cursor to the exclusive end. */
    Trial shortcut(long end);
    /** Replace consecutive internal boundaries beginning after the cursor. */
    Trial reshape(List<Knot> knots);
    /** Same transaction, checked against the exact realized cubic reference. */
    Trial reshape(List<Knot> knots, CurveConstraints constraints);
}
