// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.avoidance;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.geometry.Bounds;
import rgn.internal.jni.motion.avoidance.NativeNeighbors;
import rgn.movement.Observation;
import rgn.support.Revision;
import rgn.support.Status;

/**
 * Immutable sampled observations and their spatial index, confined to the creating thread.
 * Indices are local to the snapshot revision and their original actor order.
 */
public interface NeighborSnapshot extends AutoCloseable {
    enum Knowledge { POSITION_ONLY, LINEAR_VELOCITY }
    enum Detail {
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
    record Actor(Observation observation, Bounds envelope, Knowledge knowledge,
                 Optional<Revision> reciprocalPolicy) {
        public Actor {
            Objects.requireNonNull(observation);
            Objects.requireNonNull(envelope);
            Objects.requireNonNull(knowledge);
            Objects.requireNonNull(reciprocalPolicy);
        }
    }
    record Description(Revision revision, Revision frame, double sampledAt, double validUntil,
                       Optional<Bounds> coverage) {
        public Description {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(frame);
            Objects.requireNonNull(coverage);
        }
    }
    record Limits(long work, long maximumBytes, long maximumInputBytes, long maximumActors,
                  long maximumLeafActors, long maximumRetainedBytes, long maximumHandleBytes) {
        public Limits {
            nonnegative(work, maximumBytes, maximumInputBytes, maximumActors, maximumLeafActors,
                        maximumRetainedBytes, maximumHandleBytes);
        }
    }
    /** Maximum retained result slots across all calls, bounded also by the captured actor count. */
    record IndexLimits(long work, long maximumBytes, long maximumActors, long maximumResults,
                       long maximumHandleBytes) {
        public IndexLimits {
            nonnegative(work, maximumBytes, maximumActors, maximumResults, maximumHandleBytes);
        }
    }
    record Statistics(long work, long actors, long nodes, long observationBytes, long indexBytes,
                      long retainedBytes, long peakRetainedBytes, long controlBytes,
                      long quotaControlBytes) {}
    record Report(Status status, Detail detail, long work, long residentBytes, long peakBytes,
                  long conversionPeakBytes, long handleBytes, Optional<Statistics> statistics,
                  Optional<Throwable> failure) {}
    record Build(Report report, Optional<NeighborSnapshot> snapshot) {}
    /** The common world is present for nonempty snapshots whose actors share one exact revision. */
    record Info(Description description, Optional<Revision> world, Statistics statistics,
                long setupWork, long residentBytes, long peakBytes) {}
    record Query(Revision population, Revision frame, double time, Bounds envelope,
                 OptionalLong excluded) {
        public Query {
            Objects.requireNonNull(population);
            Objects.requireNonNull(frame);
            Objects.requireNonNull(envelope);
            Objects.requireNonNull(excluded);
        }
    }
    /** New explicit read grant for this call, never a renewal of retained setup work. */
    record QueryLimits(long work, long maximumTemporaryBytes) {
        public QueryLimits { nonnegative(work, maximumTemporaryBytes); }
    }
    record QueryStatistics(long work, long visitedNodes, long testedBodies) {}
    record IndexResult(Detail detail, long count, long requiredCount, QueryStatistics statistics) {}
    record QueryResult(Status status, boolean published, Optional<IndexResult> indexResult,
                       long work, long peakBytes) {}

    private static void nonnegative(long... values) {
        for (long value : values)
            if (value < 0)
                throw new IllegalArgumentException("Negative neighbor limit");
    }

    /** Captures observations and bounds under the explicit setup grant. */
    static Build build(Description description, List<Actor> actors, Limits limits) {
        return NativeNeighbors.build(description, actors, limits);
    }

    /** Captures the observations and borrows the host index through the snapshot's lifetime. */
    static Build indexed(Description description, List<Actor> actors, NeighborIndex index,
                         IndexLimits limits) {
        return NativeNeighbors.indexed(description, actors, index, limits);
    }

    /** Shares the index and the original setup grant. Only the new handle is charged here. */
    Build share(long maximumHandleBytes);

    Info inspect();

    /** An index outside this snapshot's actor order returns empty. */
    Optional<Actor> actor(long index);

    /**
     * Complete overlap with the closed envelope at the snapshot's sampled positions. The query
     * time checks freshness. It does not extrapolate observations. There is no distance order.
     * Only a published result changes the output prefix. The suffix and failed outputs are intact.
     */
    QueryResult query(Query query, long[] output, QueryLimits limits);

    /**
     * Prepares avoidance over the same index. Every actor must belong to the supplied world
     * revision. The preparation spends the original setup grant. The prepared snapshot keeps
     * the shared index alive independently of this view.
     */
    AvoidanceSnapshot.Preparation prepare(Revision world, AvoidanceSnapshot.Separation separation,
                                          AvoidanceSnapshot.Projection projection,
                                          long maximumHandleBytes);

    @Override void close();
}
