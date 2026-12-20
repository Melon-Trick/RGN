// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement.catalogue;

import java.util.List;
import java.util.Arrays;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.movement.catalogue.BoundCatalogue;
import rgn.movement.MovementDescription;
import rgn.movement.MovementModel;
import rgn.navigation.configuration.MovementRequest;
import rgn.support.Revision;
import rgn.support.Status;

/** Immutable native availability, independent of each profile's explicit selection.
 * Close all shares/selections. Hosted models remain caller-owned and close last. */
public interface MovementCatalogue extends AutoCloseable {
    sealed interface Definition permits Declared, Hosted {
        Revision revision();
    }
    record Declared(Revision revision, MovementDescription description) implements Definition {
        public Declared {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(description);
        }
    }
    /** Shared native model, including captures and sampled traces; opaque to patches. */
    record Hosted(Revision revision, MovementModel model) implements Definition {
        public Hosted {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(model);
        }
    }
    enum Reach { EXPLICIT_DISTANCE, FROM_MODEL }

    /** Automatic distance is resolved by the native catalogue and reported on inspection. */
    record Generation(double maximumDistance, List<Double> durations, Reach reach) {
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
    record Entry(String key, Definition definition, Generation generation) {
        public Entry {
            Objects.requireNonNull(key);
            Objects.requireNonNull(definition);
            Objects.requireNonNull(generation);
        }
    }
    /** Copied inspection, no borrowed native memory or manufactured hosted handle. */
    record EntryInfo(String key, Revision model, Generation generation,
                     Optional<MovementDescription> description) {
        public boolean hosted() { return description.isEmpty(); }
    }
    /** Trusted profile setup only; requests cannot supply this definition block. */
    record Patch(MovementRequest.Patch values, Optional<Definition> definition) {
        public Patch {
            Objects.requireNonNull(values);
            Objects.requireNonNull(definition);
        }
    }
    /** Copied metadata, with no implicit model owner. Empty description means an opaque model. */
    record DefinitionInfo(Revision model, Optional<MovementDescription> description) {
        public DefinitionInfo {
            Objects.requireNonNull(model);
            Objects.requireNonNull(description);
        }
    }
    /** Input values inspected after native capture; not an executable definition. */
    record PatchInfo(MovementRequest.Patch values, Optional<DefinitionInfo> definition) {
        public PatchInfo {
            Objects.requireNonNull(values);
            Objects.requireNonNull(definition);
        }
    }
    /** Per-new-version quotas. Shared/host payload, allocator and VM metadata are separate. */
    record Limits(long maximumEntries, long maximumKeyBytes, long maximumDurations,
                  long maximumBytes, long conversionBytes, long work, long maximumWireBytes) {
        public Limits {
            nonnegative(maximumEntries, maximumKeyBytes, maximumDurations, maximumBytes,
                        conversionBytes, work, maximumWireBytes);
        }
    }
    record InspectionLimits(long maximumKeyBytes, long maximumDurations, long maximumWireBytes) {
        public InspectionLimits {
            nonnegative(maximumKeyBytes, maximumDurations, maximumWireBytes);
        }
    }
    record SelectionLimits(long maximumEntries, long maximumKeyBytes, long maximumDurations,
                           long maximumWireBytes) {
        public SelectionLimits {
            nonnegative(maximumEntries, maximumKeyBytes, maximumDurations, maximumWireBytes);
        }
    }
    /** Native build-attempt counters, not a heap/RSS or aggregate-live-versions bound. */
    record Statistics(Revision revision, long entries, long keyBytes, long durations,
                      long sharedEntries, long externalModels, long residentBytes, long peakBytes,
                      long quotaControlBytes, long nativeWork, long work, long conversionPeakBytes,
                      long handleBytes) {}
    record Report(Status status, MovementRequest.Issue issue, Optional<Statistics> statistics,
                  long wireBytes) {}
    record Build(Report report, Optional<MovementCatalogue> catalogue) {}
    record Read(Status status, Optional<EntryInfo> entry, long wireBytes) {}
    interface Selection extends AutoCloseable {
        List<String> keys();
        List<Patch> patches();
        SelectionLimits limits();
        @Override void close();
    }
    final class CatalogueException extends IllegalStateException {
        private final Status status;
        public CatalogueException(Status status) {
            super("Movement catalogue: " + status);
            this.status = status;
        }
        public Status status() { return status; }
    }
    static Build create(Revision revision, List<Entry> entries, Limits limits) {
        return BoundCatalogue.create(revision, entries, limits);
    }
    Build derive(Revision revision, List<Entry> additions, List<Entry> replacements, Limits limits);
    MovementCatalogue share(long maximumWireBytes);
    Report inspect(long maximumWireBytes);
    Read entry(long index, InspectionLimits limits);
    Read find(String key, InspectionLimits limits);
    Selection select(List<String> keys, List<Patch> patches, SelectionLimits limits);
    default Selection select(SelectionLimits limits, String... keys) {
        if (keys.length > limits.maximumEntries())
            throw new CatalogueException(Status.MEMORY_LIMIT);
        return select(Arrays.asList(keys), List.of(), limits);
    }
    /** Capture just this model; catalogue closure never invalidates the returned reference. */
    MovementModel.Build model(String key, MovementModel.CaptureLimits limits);
    @Override void close();
    private static void nonnegative(long... values) {
        for (long value : values)
            if (value < 0)
                throw new IllegalArgumentException("Negative catalogue quota");
    }
}
