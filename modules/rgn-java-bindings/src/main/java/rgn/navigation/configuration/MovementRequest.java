// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.configuration;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.movement.catalogue.MovementCatalogue.Reach;
import rgn.navigation.configuration.NavigationRequest.Origin;
import rgn.navigation.configuration.NavigationRequest;
import rgn.support.Revision;
import rgn.support.Status;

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
    public record Generation(double maximumDistance, List<Double> durations, Reach reach) {
        public Generation {
            durations = List.copyOf(durations);
            Objects.requireNonNull(reach);
        }
        public Generation(double maximumDistance, List<Double> durations) {
            this(maximumDistance, durations, Reach.EXPLICIT_DISTANCE);
        }
        public static Generation automatic(List<Double> durations) {
            return new Generation(0, durations, Reach.FROM_MODEL);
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
    public record Limits(
        NavigationRequest.Limits navigation, long wireBytes, long inputBytes, long movementBytes) {
        public Limits {
            Objects.requireNonNull(navigation);
            if (wireBytes < 0 || inputBytes < 0 || movementBytes < 0)
                throw new IllegalArgumentException(
                    "Movement resolution quotas must be nonnegative");
        }
    }
    public enum Issue {
        NONE,
        INVALID,
        DUPLICATE_KEY,
        UNKNOWN_KEY,
        REVISION_CONFLICT,
        STALE,
        UNSUPPORTED,
        ENTRY_LIMIT,
        KEY_LIMIT,
        DURATION_LIMIT,
        WORK_LIMIT,
        MEMORY_LIMIT,
        ALLOCATION_FAILURE
    }

    public record Configuration(Revision effective, Revision catalogue, Revision profile,
        Optional<Revision> request, Origin selectionOrigin, boolean sharedTable, long selected,
        long sharedEntries, long changedEntries, long residentBytes, long peakBytes,
        long quotaControlBytes) {}
    /** Failed resolutions expose no partial configuration or child. */
    public record
        Report(Status status, long work, Issue issue, Optional<NavigationRequest.Report> navigation,
            Optional<Configuration> configuration, Optional<Configuration> repair,
            long inputPeakBytes, long tablesResidentBytes, long tablesPeakBytes) {}
}
