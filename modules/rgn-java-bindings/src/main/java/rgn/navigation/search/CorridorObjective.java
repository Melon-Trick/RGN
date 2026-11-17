// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.search;

import java.util.Objects;
import rgn.movement.MovementModel.Candidate;
import rgn.movement.MovementStatus;
import rgn.movement.MovementTrajectory;

/** A host scorer shared by plans and repairs that capture this profile. */
public record CorridorObjective(Scorer scorer) implements CorridorSelection {
    public CorridorObjective { Objects.requireNonNull(scorer); }

    @FunctionalInterface
    public interface Scorer {
        /** Score an already validated phase. READY requires a finite, nonnegative cost.
         * The same candidate and revisions must yield the same value during expansion,
         * replay and smoothing. The native planner adds these costs along a route.
         * Charge host queries to the borrowed trajectory and its scratch grant.
         * The view expires on return. Do not reenter RGN or change published state. */
        Score score(Candidate candidate, MovementTrajectory trajectory);
    }

    public record Score(MovementStatus detail, double cost) {
        public Score { Objects.requireNonNull(detail); }
    }
}
