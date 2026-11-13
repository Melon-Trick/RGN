// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.avoidance;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.movement.MovementStatus;
import rgn.movement.Observation;
import rgn.support.QueryContext;
import rgn.support.Revision;

/** Host alternatives, interpreted by the existing native continuous separation verifier. */
public final class NativeContingencies {
    private NativeContingencies() {}
    public record Description(Revision revision, Observation observation, long receiptSequence,
                              double switchOffset, double coverage) {
        public Description {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(observation);
        }
    }
    public record Result(MovementStatus detail, Optional<Bounds> bounds) {
        public Result {
            Objects.requireNonNull(detail);
            Objects.requireNonNull(bounds);
        }
    }
    @FunctionalInterface
    public interface Source {
        /** Center bounds over the closed interval, including the subsequent hold. No actuation. */
        Result bounds(double begin, double end, QueryContext context);
    }
    public record Branch(Description description, Source source) {
        public Branch {
            Objects.requireNonNull(description);
            Objects.requireNonNull(source);
        }
    }
    public record Window(Revision revision, List<Branch> branches) {
        public Window {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(branches);
        }
    }
}
