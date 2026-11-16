// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.avoidance;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.movement.MovementStatus;
import rgn.movement.Observation;
import rgn.support.QueryContext;
import rgn.support.Revision;

/** A host alternative after a clock boundary, checked against an applied engagement.
 * The host keeps the description and bounds stable during the proposal. The population's
 * speed, hull and tracking-error bounds also apply to the alternative and its hold. */
public sealed interface Contingency permits Contingency.Branch, Contingency.Window {
    /** Times are offsets from the applied observation, in the engagement's units. */
    record Description(Revision revision, Observation observation, long receiptSequence,
                       double switchOffset, double coverage) {
        public Description {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(observation);
        }
    }
    record Result(MovementStatus detail, Optional<Bounds> bounds) {
        public Result {
            Objects.requireNonNull(detail);
            Objects.requireNonNull(bounds);
        }
    }
    @FunctionalInterface
    interface Source {
        /** Center bounds over the closed interval, including the subsequent hold.
         * This synchronous query borrows context and has no actuation privileges. */
        Result bounds(double begin, double end, QueryContext context);
    }
    record Branch(Description description, Source source) implements Contingency {
        public Branch {
            Objects.requireNonNull(description);
            Objects.requireNonNull(source);
        }
    }
    /** Branches are borrowed in strictly increasing switch-offset order for the proposal. */
    record Window(Revision revision, List<Branch> branches) implements Contingency {
        public Window {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(branches);
        }
    }
}
