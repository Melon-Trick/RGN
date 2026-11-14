// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.geometry.volume;

import java.util.Objects;
import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.geometry.volume.VolumeGeometry.Cell;
import rgn.geometry.volume.VolumeGeometry.CellRef;
import rgn.geometry.volume.VolumeGeometry.Detail;
import rgn.geometry.volume.VolumeGeometry.Info;
import rgn.geometry.volume.VolumeGeometry.Statistics;
import rgn.geometry.volume.VolumeGeometry.Visitor;
import rgn.geometry.volume.VolumeProvider;
import rgn.internal.jni.support.NativeOwner;
import rgn.navigation.volume.VolumeHost.Classifier;
import rgn.navigation.volume.VolumeHost.Region;
import rgn.navigation.volume.VolumeRequest.Domain;
import rgn.support.Revision;
import rgn.support.Status;

/** Owns the actual C++ Volume; coherent public factory cutover remains separate.
 * All coordinates are local. The classifier is borrowed only during build.
 * Counters exclude JVM/host allocations, shared_ptr control and allocator metadata. */
public final class NativeVolume extends NativeOwner {
    public record ExternalLimits(long maximumControlBytes, long maximumScratchBytes,
                                 long maximumHandleBytes) {
        public ExternalLimits {
            if (maximumControlBytes < 0 || maximumScratchBytes < 0 || maximumHandleBytes < 0)
                throw new IllegalArgumentException("Negative external volume limit");
        }
    }
    public record Limits(long work, long temporaryBytes, long retainedBytes, long cells,
                         long maximumHandleBytes) {
        public Limits {
            if (work < 0 || temporaryBytes < 0 || retainedBytes < 0 || cells < 0 ||
                maximumHandleBytes < 0)
                throw new IllegalArgumentException("Negative volume limit");
        }
    }
    public record QueryLimits(long work, long scratchBytes) {
        public QueryLimits {
            if (work < 0 || scratchBytes < 0)
                throw new IllegalArgumentException("Negative volume query limit");
        }
    }
    /** handleBytes is the required peer size, including on preflight refusal. */
    public record Report(Status status, Detail detail, long work, Statistics statistics,
                         long handleBytes, Optional<Throwable> failure) {}
    public record Build(Report report, Optional<NativeVolume> volume) {}
    public record QueryReport(Status status, Detail detail, Revision revision, long work,
                              long peakTemporaryBytes, long visitedCells, long offeredCells,
                              Status callbackStatus, Optional<Throwable> failure) {}
    public record CellResult(QueryReport report, Optional<Cell> cell) {}
    public record RegionResult(QueryReport report, Optional<Region> region) {}

    public static VolumeControls controls() { return controlsValue(); }
    public boolean captured() {
        long handle = enter();
        try {
            return capturedValue(handle);
        } finally {
            leave();
        }
    }
    private NativeVolume(long handle) { super(handle); }
    /** Fixed native adapter size, excluding peer/shared_ptr/JVM/host/allocator costs. */
    public static long externalControlBytes() { return externalControlValue(); }
    public static Build attach(Info metadata, VolumeProvider provider, ExternalLimits limits) {
        return attachValue(Objects.requireNonNull(metadata), Objects.requireNonNull(provider),
                           Objects.requireNonNull(limits));
    }
    public static Build build(Revision revision, Domain domain, Classifier classifier,
                              Limits limits) {
        return buildValue(Objects.requireNonNull(revision), Objects.requireNonNull(domain),
                          Objects.requireNonNull(classifier), Objects.requireNonNull(limits));
    }
    /** O(1) shared native owner; source closure does not close the captured volume. */
    public Build share(long maximumHandleBytes) {
        if (maximumHandleBytes < 0)
            throw new IllegalArgumentException("Negative volume handle limit");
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
    public CellResult locate(Vec3 local, QueryLimits limits) {
        Objects.requireNonNull(local);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return locateValue(handle, local, limits);
        } finally {
            leave();
        }
    }
    public CellResult cell(CellRef reference, QueryLimits limits) {
        Objects.requireNonNull(reference);
        Objects.requireNonNull(reference.revision());
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return cellValue(handle, reference, limits);
        } finally {
            leave();
        }
    }
    public RegionResult classify(Bounds local, QueryLimits limits) {
        Objects.requireNonNull(local);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return classifyValue(handle, local, limits);
        } finally {
            leave();
        }
    }
    public QueryReport visit(Bounds local, Visitor visitor, QueryLimits limits) {
        Objects.requireNonNull(local);
        Objects.requireNonNull(visitor);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return visitValue(handle, local, visitor, limits);
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native VolumeControls controlsValue();
    private static native boolean capturedValue(long handle);
    private static native long externalControlValue();
    private static native Build attachValue(Info metadata, VolumeProvider provider,
                                            ExternalLimits limits);

    private static native Build buildValue(Revision revision, Domain domain, Classifier classifier,
                                           Limits limits);
    private static native Build shareValue(long handle, long maximumHandleBytes);
    private static native Info inspectValue(long handle);
    private static native CellResult locateValue(long handle, Vec3 local, QueryLimits limits);
    private static native CellResult cellValue(long handle, CellRef reference, QueryLimits limits);
    private static native RegionResult classifyValue(long handle, Bounds local, QueryLimits limits);
    private static native QueryReport visitValue(long handle, Bounds local, Visitor visitor,
                                                 QueryLimits limits);
    private static native void destroyValue(long handle);
}
