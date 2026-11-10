// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.internal.transport.steering.NativeSteeringProgram;
import rgn.motion.steering.Steering.ExtendedComposition;
import rgn.motion.steering.Steering.ExtendedReport;
import rgn.motion.steering.Steering.Input;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.SpringSettings;
import rgn.support.Status;

/** Native-owned conditional recipes. Guards and branch selection are evaluated only in C++.
 * Owners, builders and operations are confined to their creating thread; snapshots are values.
 * Preference is not physical admission or an execution authority.
 */
// clang-format off: Java non-sealed is one contextual keyword, not arithmetic.
public non-sealed interface SteeringProgram extends SteeringChoice {
    // clang-format on
    /** Payload caps exclude inherited recipe payloads, VM objects and allocator metadata.
     * Wire bounds setup buffers, independently of guard/program/conversion payloads.
     */
    record
        Limits(SteeringGuard.Limits guards, long maximumGuardBytes, long maximumChoices,
               long maximumBytes, long maximumConversionBytes, long maximumWireBytes, long work) {
        public Limits {
            Objects.requireNonNull(guards);
            if (maximumGuardBytes < 0 || maximumChoices < 0 || maximumChoices > Integer.MAX_VALUE ||
                maximumBytes < 0 || maximumConversionBytes < 0 || maximumWireBytes < 0 || work < 0)
                throw new IllegalArgumentException("Invalid steering program limits");
        }
    }
    record Branch(SteeringGuard guard, SteeringRecipe.Axes recipe) {
        public Branch {
            Objects.requireNonNull(guard);
            Objects.requireNonNull(recipe);
        }
    }
    record Snapshot(List<Branch> branches, SteeringRecipe.Axes fallback, long nodes) {
        public Snapshot {
            branches = List.copyOf(branches);
            Objects.requireNonNull(fallback);
        }
        public long choices() {
            return (long)branches.size() + 1;
        }
        public SteeringRecipe.Axes choice(long branch) {
            if (branch < 0 || branch >= choices())
                throw new IndexOutOfBoundsException("Unknown steering branch");
            return branch == branches.size() ? fallback : branches.get((int)branch).recipe();
        }
    }
    record Report(Status status, Issue issue, long work, long guardResidentBytes,
                  long guardPeakBytes, long programResidentBytes, long programPeakBytes,
                  long conversionPeakBytes, long quotaControlBytes, long handleBytes,
                  long wireBytes, long capturedHandlePeakBytes) {}
    record Build(Report report, Optional<SteeringProgram> program) {}

    /** Callback-scoped view, valid only on the calling thread until acquire returns.
     * consume declares external host work; an ignored overdraw still exhausts the native grant.
     * It does not measure CPU time. Java encoding work is separately bounded by the wire cap.
     */
    interface Acquisition {
        long branch();
        /** Copies the selected native axes once on demand under the evaluation key/wire caps.
         * Returned values are owned; quota refusal remains effective if caught by the source. */
        SteeringRecipe.Axes recipe();
        long remainingWork();
        boolean consume(long credits);
    }
    record Observation(Status status, Issue issue, ExtendedComposition composition) {
        public Observation {
            Objects.requireNonNull(status);
            Objects.requireNonNull(issue);
        }
        public static Observation ready(ExtendedComposition composition) {
            return new Observation(Status.READY, Issue.NONE, Objects.requireNonNull(composition));
        }
        public static Observation refused(Status status, Issue issue) {
            if (status == Status.READY)
                throw new IllegalArgumentException("A refusal cannot be READY");
            return new Observation(status, issue, null);
        }
    }
    @FunctionalInterface
    interface ObservationSource {
        Observation acquire(Acquisition request);
    }
    /** Native diagnostics and selected index survive source refusal, even before an epoch exists.
     * Exceptions are contained at the upcall and retained here; no exception crosses the ABI.
     */
    record Evaluation(ExtendedReport preference, OptionalLong branch,
                      Optional<Throwable> callbackFailure) {}

    static Builder builder(Limits limits) {
        return new Builder(Objects.requireNonNull(limits));
    }
    Snapshot snapshot();
    Report report();
    SteeringProgram share(long maximumWireBytes);
    Evaluation compose(Input input, ObservationSource source);
    Evaluation compose(Input input, ObservationSource source, SpringSettings spring);
    /** Opens one native physical authority; the request must carry an Acquired intent. */
    default SteeringPhase.Preparation preparePhase(SteeringPhase.Request request,
                                                   SteeringPhase.Host host) {
        return preparePhase(request, host, null);
    }
    default SteeringPhase.Preparation preparePhase(SteeringPhase.Request request,
                                                   SteeringPhase.Host host,
                                                   SteeringPhase.Boundary boundary) {
        return SteeringPhase.prepareProgram(this, request, host, boundary);
    }
    @Override void close();

    /** Use try-with-resources, including on failed or abandoned builds. when/otherwise
     * share recipes immediately. A successful build releases captures and returns an
     * independent program; a failed build keeps captures until close can release them.
     */
    final class Builder implements AutoCloseable {
        private final NativeSteeringProgram.Setup setup;
        private Builder(Limits limits) {
            setup = new NativeSteeringProgram.Setup(limits);
        }
        public Builder when(SteeringGuard guard, SteeringRecipe recipe) {
            setup.when(guard, recipe);
            return this;
        }
        public Builder otherwise(SteeringRecipe recipe) {
            setup.otherwise(recipe);
            return this;
        }
        public Build build() {
            return setup.build();
        }
        @Override
        public void close() {
            setup.close();
        }
    }
}
