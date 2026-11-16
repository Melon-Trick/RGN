// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.geometry.volume;

import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.geometry.volume.BoundVolume;
import rgn.navigation.volume.VolumeHost.Classifier;
import rgn.navigation.volume.VolumeHost.Region;
import rgn.navigation.volume.VolumeRequest.Domain;
import rgn.support.Revision;
import rgn.support.Status;

/** Immutable native volume. Coordinates are local; known space is not necessarily free.
 * Build consumes the classifier synchronously. Queries never retain callbacks or a tree copy. */
public interface VolumeGeometry extends AutoCloseable {
    enum Detail {
        UNAVAILABLE,
        READY,
        OUTSIDE,
        INVALID_INPUT,
        INVALID_SETTINGS,
        NUMERIC_RANGE,
        WORK_LIMIT,
        CELL_LIMIT,
        TEMPORARY_MEMORY_LIMIT,
        RETAINED_MEMORY_LIMIT,
        ALLOCATION_FAILURE,
        RESOURCE_FAILURE,
        CALLBACK_FAILURE,
        STALE,
        STOPPED,
        MISSING_DATA,
        UNSUPPORTED
    }
    record Limits(long work, long temporaryBytes, long retainedBytes, long cells,
                  long maximumWireBytes) {
        public Limits {
            if (work < 0 || temporaryBytes < 0 || retainedBytes < 0 || cells < 0 ||
                maximumWireBytes < 0)
                throw new IllegalArgumentException("Negative volume limit");
        }
    }
    record Statistics(long work, long classifications, long cells, long branches, long leaves,
                      long freeLeaves, long blockedLeaves, long mixedLeaves, long unknownLeaves,
                      long peakTemporaryBytes, long retainedBytes, long peakRetainedBytes,
                      long controlBytes, long descriptorBytes, int deepestLeaf) {}
    enum StorageKind { NATIVE, EXTERNAL }
    /** External geometric counts and storage bytes are producer-declared. Native payload
     * allocation counters exclude external storage, VM/allocator overhead and process RSS. */
    record Info(Revision revision, Vec3 origin, Bounds localBounds, int maximumDepth,
                boolean fullyKnown, Statistics statistics, StorageKind storageKind,
                long declaredExternalBytes) {}
    /** requiredControlBytes is attach preflight, including quota refusal; zero means unobserved.
     * It is distinct from the actual allocations published (none on refusal). */
    record BuildReport(Status status, Detail detail, long work, Statistics statistics,
                       long transportControlBytes, long wireBytes, long requiredControlBytes,
                       Optional<Throwable> failure) {
        public BuildReport(Status status, Detail detail, long work, Statistics statistics,
                           long transportControlBytes, long wireBytes,
                           Optional<Throwable> failure) {
            this(status, detail, work, statistics, transportControlBytes, wireBytes, 0, failure);
        }
    }
    record Build(BuildReport report, Optional<VolumeGeometry> volume) {}
    record ProviderLimits(long maximumControlBytes, long maximumScratchBytes, long maximumWireBytes,
                          long maximumCallbackBytes) {
        public ProviderLimits {
            if (maximumControlBytes < 0 || maximumScratchBytes < 0 || maximumWireBytes < 0 ||
                maximumCallbackBytes < 0)
                throw new IllegalArgumentException("Negative provider limit");
        }
    }
    record QueryLimits(long work, long scratchBytes, long maximumWireBytes) {
        public QueryLimits {
            if (work < 0 || scratchBytes < 0 || maximumWireBytes < 0)
                throw new IllegalArgumentException("Negative volume query limit");
        }
    }
    /** IDs are valid only under their revision. uint32 values are exposed as nonnegative longs. */
    record CellRef(Revision revision, long value) {}
    record Cell(CellRef reference, Bounds bounds, Region region, int depth, boolean leaf) {}
    record QueryReport(Status status, Detail detail, Revision revision, long work,
                       long peakTemporaryBytes, long visitedCells, long offeredCells,
                       Status callbackStatus, long wireBytes, Optional<Throwable> failure) {}
    record CellResult(QueryReport report, Optional<Cell> cell) {}
    record RegionResult(QueryReport report, Optional<Region> region) {}
    /** READY continues, CANCELLED stops, WORK_LIMIT refuses callback work; other codes fail. */
    record Visit(Status status, long work) {}
    @FunctionalInterface
    interface Visitor {
        Visit offer(Cell cell, long availableWork);
    }
    static Build build(Revision revision, Domain domain, Classifier classifier, Limits limits) {
        return BoundVolume.build(revision, domain, classifier, limits);
    }
    /** Attach the actual provider, without rebuilding it. External storage/cell counts are
     * declared, allocation/build fields zero, storageKind EXTERNAL. Closing refuses while
     * a context retains the provider; a refusal keeps all callbacks usable. */
    static Build attach(Info metadata, VolumeProvider provider, ProviderLimits limits) {
        return BoundVolume.attach(metadata, provider, limits);
    }
    Info inspect(long maximumWireBytes);
    CellResult locate(Vec3 local, QueryLimits limits);
    CellResult cell(CellRef reference, QueryLimits limits);
    RegionResult classify(Bounds local, QueryLimits limits);
    /** Reports the visit outcome, the traversal detail and the terminal visitor reply. */
    QueryReport visit(Bounds local, Visitor visitor, QueryLimits limits);
    void close();
}
