// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import java.util.Objects;
import rgn.movement.MovementModel.Candidate;

/** Optional read-only host measurement for a phase already checked by RGN. */
@FunctionalInterface
public interface CorridorClearance {
    /** Return a conservative lower bound on the distance, in world units, from
     * the entire swept body to relevant obstacles. Allowed contacts are excluded.
     * Return MISSING_DATA when geometry cannot cover the sweep. A READY distance
     * must be finite and nonnegative. The result must be reproducible for the
     * same candidate and revision.
     *
     * The trajectory includes the shared work and scratch grant. Charge host
     * queries there and return WORK_LIMIT if it is exhausted. Its native view
     * expires on return. Do not reenter RGN or change the world in this callback.
     */
    Measurement measure(Candidate candidate, MovementTrajectory trajectory);

    record Measurement(MovementStatus detail, double distance) {
        public Measurement { Objects.requireNonNull(detail); }
    }
}
