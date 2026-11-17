// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import rgn.geometry.Bounds;
import rgn.support.Status;

/** Owner-thread physical validation under the request's coherent world revision. */
@FunctionalInterface
public interface MovementValidator {
    /** READY certifies the whole body/contact trajectory. Bounds enclose its reference point. */
    Validation validate(long body, MovementPhase phase, Bounds referenceBounds, long availableWork);

    /** Captured with the planning world. Null means no clearance capability. */
    default CorridorClearance routeClearance() { return null; }

    /** A validator requiring the full native trajectory; usable as a five-argument lambda.
     * Queries consume the same native grant. Report only additional host work in Validation.work. */
    @FunctionalInterface
    interface WithTrajectory extends MovementValidator {
        Validation validate(long body, MovementPhase phase, Bounds referenceBounds,
                            MovementTrajectory trajectory, long availableWork);
        @Override
        default Validation validate(long body, MovementPhase phase, Bounds referenceBounds,
                                    long availableWork) {
            return new Validation(Status.UNSUPPORTED, 0);
        }
    }

    record Validation(Status status, long work) {}
}
