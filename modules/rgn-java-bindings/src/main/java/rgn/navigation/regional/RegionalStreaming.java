// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.regional;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.function.Function;
import rgn.internal.jni.navigation.regional.NativeRegionalStreaming;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.ground.GroundRequest.Mesh;
import rgn.navigation.volume.VolumeHost.Classifier;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;

/** Owner-thread scheduling and resident geometry, with explicit work on host worker threads. */
public interface RegionalStreaming extends AutoCloseable {
    record Key(Revision world, Revision region, Revision construction, Domain domain) {}

    record Capacity(int entries, int observations, int frameKeys, int requests,
                    int inFlight, int corridorLookahead, long residentBytes, long controlBytes) {
        public Capacity {
            if (entries < 0 || observations < 0 || frameKeys < 0 || requests < 0 ||
                inFlight < 0 || corridorLookahead < 0 || residentBytes < 0 || controlBytes < 0)
                throw new IllegalArgumentException("Streaming capacities must be nonnegative");
        }
    }

    record Limits(Capacity capacity, long constructionWork, long resourceBytesPerJob,
                  long externalBytesPerJob, long minimumStableFrames) {
        public Limits {
            Objects.requireNonNull(capacity);
            if (constructionWork < 0 || resourceBytesPerJob < 0 || externalBytesPerJob < 0 ||
                minimumStableFrames < 0)
                throw new IllegalArgumentException("Streaming limits must be nonnegative");
        }
    }

    record FrameLimits(long number, long work, int submissions, int completions) {
        public FrameLimits {
            if (number < 0 || work < 0 || submissions < 0 || completions < 0)
                throw new IllegalArgumentException("Frame limits must be nonnegative");
        }
    }

    /** Borrowed for advance. The corridor starts with the next detail to prepare. */
    record Observation(Optional<Key> awaited, List<Key> corridor) {}

    /** An empty changedFrame marks a stable baseline. The frame number uses the owner's clock. */
    record Freshness(Status status, Optional<Long> changedFrame, long work) {}

    @FunctionalInterface
    interface RevisionView {
        /** Owner thread. Report STALE for retired keys and MISSING_DATA for unknown coverage. */
        Freshness inspect(Key key, long availableWork);
    }

    record GeometryLimits(long temporaryBytes, long retainedBytes, long cells) {
        public GeometryLimits {
            if (temporaryBytes < 0 || retainedBytes < 0 || cells < 0)
                throw new IllegalArgumentException("Geometry limits must be nonnegative");
        }
    }

    sealed interface Geometry permits Ground, Volume {}
    record Ground(Mesh mesh, GeometryLimits limits) implements Geometry {}
    record Volume(VolumeRequest.Domain domain, Classifier classifier, GeometryLimits limits)
        implements Geometry {}
    record Construction(Status status, Geometry geometry, long work) {}

    @FunctionalInterface
    interface Builder {
        /**
         * Called on a host worker. Geometry and any classifier must be an immutable snapshot
         * of the exact key and remain valid for the job. Multiple workers may run concurrently.
         * READY supplies a geometry. Refusals carry their status and work.
         */
        Construction geometry(Key key, long maximumInputBytes, long availableWork);
    }

    record Progress(long requests, long coalesced, long resident, long inFlight,
                    long submitted, long published, long discarded, long stale,
                    long unavailable, long stabilizing, boolean requestLimit,
                    boolean inFlightLimit, boolean executorBusy, boolean prefetchPressure) {}
    record Residence(long residentBytes, long peakBytes, long reservedBytes, long controlBytes) {}
    record Frame(Status status, Optional<Key> refusedKey, long work,
                 Progress progress, Residence residence) {}

    /** Open with the RGN native library already loaded. */
    static RegionalStreaming open(Limits limits, RevisionView revisions, Builder builder) {
        return NativeRegionalStreaming.open(limits, revisions, builder);
    }

    /** Owner thread. This call admits jobs and collects completions. */
    Frame advance(List<Observation> observations, FrameLimits limits);

    /**
     * Owner-thread provider for ordinary regional refinement. The descriptions supply
     * anchors, placements, samplers and movement selection. Construction comes from
     * the published key and is shared by all windows that select it.
     */
    RegionalGeometry.Provider residentProvider(RegionalGeometry.Provider descriptions,
                                                Function<Revision, Key> keys);

    /**
     * Worker only. Runs one accepted job if available, using the host's scheduling policy.
     * The owner can schedule workers from the submitted count or share them across frames.
     */
    boolean runOne();

    /** Owner thread, outside a frame. Waits for in-progress worker calls and retires the queue. */
    @Override void close();
}
