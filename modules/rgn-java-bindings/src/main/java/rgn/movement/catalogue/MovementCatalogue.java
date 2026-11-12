// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement.catalogue;

import java.util.List;
import java.util.Arrays;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.internal.runtime.movement.catalogue.NativeMovementCatalogue;
import rgn.movement.Contact;
import rgn.movement.EndpointSupport;
import rgn.movement.GravityTransfer;
import rgn.movement.MovementModel;
import rgn.internal.runtime.movement.NativeMovementModel;
import rgn.movement.MovementMetric;
import rgn.navigation.configuration.MovementRequest;
import rgn.support.Revision;
import rgn.support.Status;

/** Immutable native availability, independent of each profile's explicit selection.
 * Close all shares/selections. Hosted models remain caller-owned and close last. */
public interface MovementCatalogue extends AutoCloseable {
    /** Current native cubic interpreter parameters, not a named game action. */
    record Description(double maximumSpeed, double maximumAcceleration, double maximumRange,
                       double maximumDuration, double costPerSecond, double fixedCost, int priority,
                       MovementMetric metric, Contact contact, EndpointSupport endpoints,
                       OptionalDouble maximumControlAcceleration, boolean poseFromWorld,
                       Optional<GravityTransfer> transfer) {
        public Description {
            Objects.requireNonNull(metric);
            Objects.requireNonNull(contact);
            Objects.requireNonNull(endpoints);
            Objects.requireNonNull(maximumControlAcceleration);
            Objects.requireNonNull(transfer);
        }
    }
    sealed interface Definition permits Declared, Hosted {
        Revision revision();
    }
    record Declared(Revision revision, Description description) implements Definition {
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
    /** Full setup generation; restrictions imposed on requests are resolved natively. */
    record Generation(double maximumDistance, List<Double> durations) {
        public Generation { durations = List.copyOf(durations); }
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
                     Optional<Description> description) {
        public boolean hosted() { return description.isEmpty(); }
    }
    /** Trusted profile setup only; requests cannot supply this definition block. */
    record Patch(MovementRequest.Patch values, Optional<Definition> definition) {
        public Patch {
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
        return NativeMovementCatalogue.create(null, revision, entries, List.of(), limits);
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
    default MovementModel.Build model(String key, MovementModel.CaptureLimits limits) {
        return NativeMovementModel.capture(this, key, limits);
    }
    @Override void close();
    private static void nonnegative(long... values) {
        for (long value : values)
            if (value < 0)
                throw new IllegalArgumentException("Negative catalogue quota");
    }
}
