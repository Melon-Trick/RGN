// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.avoidance;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.geometry.Bounds;
import rgn.internal.jni.support.NativeOwner;
import rgn.movement.Observation;
import rgn.support.Revision;
import rgn.support.Status;

/** Actual immutable NeighborSource; indices belong to its revision, not to body IDs. */
public final class NativeNeighbors extends NativeOwner {
    public enum Knowledge { POSITION_ONLY, LINEAR_VELOCITY }
    public enum Detail {
        READY,
        INVALID_INPUT,
        INVALID_SETTINGS,
        STALE,
        INCOMPATIBLE_FRAME,
        MISSING_COVERAGE,
        ACTOR_LIMIT,
        DUPLICATE_BODY,
        WORK_LIMIT,
        MEMORY_LIMIT,
        ALLOCATION_FAILURE,
        RESOURCE_FAILURE,
        OUTPUT_LIMIT,
        NUMERIC_RANGE
    }
    public record Actor(Observation observation, Bounds envelope, Knowledge knowledge,
                        Optional<Revision> reciprocalPolicy) {
        public Actor {
            Objects.requireNonNull(observation);
            Objects.requireNonNull(envelope);
            Objects.requireNonNull(knowledge);
            Objects.requireNonNull(reciprocalPolicy);
        }
    }
    public record Description(Revision revision, Revision frame, double sampledAt,
                              double validUntil, Optional<Bounds> coverage) {
        public Description {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(frame);
            Objects.requireNonNull(coverage);
        }
    }
    public record
        Limits(long work, long maximumBytes, long maximumInputBytes, long maximumActors,
               long maximumLeafActors, long maximumRetainedBytes, long maximumHandleBytes) {
        public Limits {
            nonnegative(work, maximumBytes, maximumInputBytes, maximumActors, maximumLeafActors,
                        maximumRetainedBytes, maximumHandleBytes);
        }
    }
    public record Statistics(long work, long actors, long nodes, long observationBytes,
                             long indexBytes, long retainedBytes, long peakRetainedBytes,
                             long controlBytes, long quotaControlBytes) {}
    public record Report(Status status, Detail detail, long work, long residentBytes,
                         long peakBytes, long conversionPeakBytes, long handleBytes,
                         Optional<Statistics> statistics, Optional<Throwable> failure) {}
    public record Build(Report report, Optional<NativeNeighbors> neighbors) {}
    public record Info(Description description, Statistics statistics, long setupWork,
                       long residentBytes, long peakBytes) {}
    public record Query(Revision population, Revision frame, double time, Bounds envelope,
                        OptionalLong excluded) {
        public Query {
            Objects.requireNonNull(population);
            Objects.requireNonNull(frame);
            Objects.requireNonNull(envelope);
            Objects.requireNonNull(excluded);
        }
    }
    /** New explicit read grant for this call, never a renewal of retained setup work. */
    public record QueryLimits(long work, long maximumTemporaryBytes) {
        public QueryLimits { nonnegative(work, maximumTemporaryBytes); }
    }
    public record QueryStatistics(long work, long visitedNodes, long testedBodies) {}
    public record
        NativeResult(Detail detail, long count, long requiredCount, QueryStatistics statistics) {}
    public record QueryResult(Status status, boolean published, Optional<NativeResult> nativeResult,
                              long work, long peakBytes) {}
    private NativeNeighbors(long handle) { super(handle); }
    private static void nonnegative(long... values) {
        for (long value : values)
            if (value < 0)
                throw new IllegalArgumentException("Negative neighbor limit");
    }
    public static Build build(Description description, List<Actor> actors, Limits limits) {
        return buildValue(Objects.requireNonNull(description), Objects.requireNonNull(actors),
                          Objects.requireNonNull(limits));
    }
    public Build share(long maximumHandleBytes) {
        nonnegative(maximumHandleBytes);
        long handle = enter();
        try {
            return shareValue(handle, maximumHandleBytes);
        } finally {
            leave();
        }
    }
    public Info inspect() {
        long handle = enter();
        try {
            return inspectValue(handle);
        } finally {
            leave();
        }
    }
    public Optional<Actor> actor(long index) {
        nonnegative(index);
        long handle = enter();
        try {
            return actorValue(handle, index);
        } finally {
            leave();
        }
    }
    /** Synchronous borrow. Failure leaves output byte-for-byte unchanged; no distance order. */
    public QueryResult query(Query query, long[] output, QueryLimits limits) {
        Objects.requireNonNull(query);
        Objects.requireNonNull(output);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return queryValue(handle, query, output, limits);
        } finally {
            leave();
        }
    }
    /** Uses the shared setup grant. Sharing or retrying does not reset it. */
    public NativePopulation.Build prepare(NativePopulation.Settings settings,
                                          long maximumHandleBytes) {
        Objects.requireNonNull(settings);
        nonnegative(maximumHandleBytes);
        long handle = enter();
        try {
            return prepareValue(handle, settings, maximumHandleBytes);
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native Build buildValue(Description description, List<Actor> actors,
                                           Limits limits);
    private static native Build shareValue(long handle, long maximumHandleBytes);
    private static native Info inspectValue(long handle);
    private static native Optional<Actor> actorValue(long handle, long index);
    private static native QueryResult queryValue(long handle, Query query, long[] output,
                                                 QueryLimits limits);
    private static native NativePopulation.Build
    prepareValue(long handle, NativePopulation.Settings settings, long maximumHandleBytes);
    private static native void destroyValue(long handle);
}
