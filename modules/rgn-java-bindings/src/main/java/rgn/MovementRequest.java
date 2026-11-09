// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Revision;
import rgn.NavigationRequest.Origin;
import rgn.internal.ffm.RgnNative;

/** Pure request data. Physics and interpretation remain native and host-owned. */
public record MovementRequest(Optional<List<String>> selection, List<Patch> overrides) {
    public MovementRequest {
        selection = Objects.requireNonNull(selection).map(List::copyOf);
        overrides = List.copyOf(overrides);
    }
    public record Policy(boolean selection, boolean objective, boolean generation) {}
    /** A changed objective needs a new model revision; it cannot change physical limits. */
    public record Objective(Revision model, double costPerSecond, double fixedCost, int priority) {
        public Objective {
            Objects.requireNonNull(model);
        }
    }
    /** A request may only restrict the profile's distance and duration multiset. */
    public record Generation(double maximumDistance, List<Double> durations) {
        public Generation {
            durations = List.copyOf(durations);
        }
    }
    public record
        Patch(String key, Optional<Objective> objective, Optional<Generation> generation) {
        public Patch {
            Objects.requireNonNull(key);
            Objects.requireNonNull(objective);
            Objects.requireNonNull(generation);
        }
    }
    /** Separate Java input, native conversion and combined new table payload quotas.
     * Fixed navigation/control allocations, inherited tables and VM/host storage are separate. */
    public record Limits(NavigationRequest.Limits navigation, long wireBytes, long inputBytes,
                         long movementBytes) {
        public Limits {
            Objects.requireNonNull(navigation);
            if (wireBytes < 0 || inputBytes < 0 || movementBytes < 0)
                throw new IllegalArgumentException(
                    "Movement resolution quotas must be nonnegative");
        }
    }
    public enum Issue {
        NONE(RgnNative.rgnMovementIssueNone()),
        INVALID(RgnNative.rgnMovementIssueInvalid()),
        DUPLICATE_KEY(RgnNative.rgnMovementIssueDuplicateKey()),
        UNKNOWN_KEY(RgnNative.rgnMovementIssueUnknownKey()),
        REVISION_CONFLICT(RgnNative.rgnMovementIssueRevisionConflict()),
        STALE(RgnNative.rgnMovementIssueStale()),
        UNSUPPORTED(RgnNative.rgnMovementIssueUnsupported()),
        ENTRY_LIMIT(RgnNative.rgnMovementIssueEntryLimit()),
        KEY_LIMIT(RgnNative.rgnMovementIssueKeyLimit()),
        DURATION_LIMIT(RgnNative.rgnMovementIssueDurationLimit()),
        WORK_LIMIT(RgnNative.rgnMovementIssueWorkLimit()),
        MEMORY_LIMIT(RgnNative.rgnMovementIssueMemoryLimit()),
        ALLOCATION_FAILURE(RgnNative.rgnMovementIssueAllocationFailure());
        private final int wire;
        private static final Issue[] VALUES = values();
        Issue(int wire) {
            this.wire = wire;
        }
        static Issue fromWire(int wire) {
            for (var issue : VALUES)
                if (issue.wire == wire)
                    return issue;
            throw new LinkageError("Unknown movement configuration issue: " + wire);
        }
    }
    public record
        Configuration(Revision effective, Revision catalogue, Revision profile,
                      Optional<Revision> request, Origin selectionOrigin, boolean sharedTable,
                      long selected, long sharedEntries, long changedEntries, long residentBytes,
                      long peakBytes, long quotaControlBytes) {}
    /** Failed resolutions expose no partial configuration or child. */
    public record
        Report(Status status, long work, Issue issue, Optional<NavigationRequest.Report> navigation,
               Optional<Configuration> configuration, Optional<Configuration> repair,
               long inputPeakBytes, long tablesResidentBytes, long tablesPeakBytes) {}
}
