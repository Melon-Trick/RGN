// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement.catalogue;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.support.NativeOwner;
import rgn.movement.MovementModel;
import rgn.movement.catalogue.MovementCatalogue.Entry;
import rgn.movement.catalogue.MovementCatalogue.Patch;
import rgn.movement.catalogue.MovementCatalogue.InspectionLimits;
import rgn.movement.catalogue.MovementCatalogue.Read;
import rgn.movement.catalogue.MovementCatalogue.Report;
import rgn.support.Revision;

/** Actual native catalogue owner. Selection/profile integration precedes public-factory switching. */
public final class NativeCatalogue extends NativeOwner {
    public record
        Limits(long maximumEntries, long maximumKeyBytes, long maximumDurations, long maximumBytes,
               long conversionBytes, long work, long maximumHandleBytes) {
        public Limits {
            if (maximumEntries < 0 || maximumKeyBytes < 0 || maximumDurations < 0 ||
                maximumBytes < 0 || conversionBytes < 0 || work < 0 || maximumHandleBytes < 0)
                throw new IllegalArgumentException("Negative native catalogue quota");
        }
    }
    public record Build(Report report, Optional<NativeCatalogue> catalogue) {}
    private NativeCatalogue(long handle) { super(handle); }
    public static CatalogueControls controls() { return controlsValue(); }
    public static Build create(Revision revision, List<Entry> entries, Limits limits) {
        return createValue(null, Objects.requireNonNull(revision), Objects.requireNonNull(entries),
                           List.of(), Objects.requireNonNull(limits));
    }
    public Build derive(Revision revision, List<Entry> added, List<Entry> replaced, Limits limits) {
        return createValue(this, Objects.requireNonNull(revision), Objects.requireNonNull(added),
                           Objects.requireNonNull(replaced), Objects.requireNonNull(limits));
    }
    public static Build createProjected(Revision revision, List<Entry> entries, Limits limits,
                                        long maximumProjectionBytes) {
        projection(maximumProjectionBytes);
        return createProjectedValue(null, Objects.requireNonNull(revision),
                                    Objects.requireNonNull(entries), List.of(),
                                    Objects.requireNonNull(limits), maximumProjectionBytes);
    }
    public Build deriveProjected(Revision revision, List<Entry> added, List<Entry> replaced,
                                 Limits limits, long maximumProjectionBytes) {
        projection(maximumProjectionBytes);
        return createProjectedValue(this, Objects.requireNonNull(revision),
                                    Objects.requireNonNull(added), Objects.requireNonNull(replaced),
                                    Objects.requireNonNull(limits), maximumProjectionBytes);
    }
    public Build shareProjected(long maximumHandleBytes, long maximumProjectionBytes) {
        projection(maximumHandleBytes);
        projection(maximumProjectionBytes);
        long handle = enter();
        try {
            return shareProjectedValue(handle, maximumHandleBytes, maximumProjectionBytes);
        } finally {
            leave();
        }
    }
    public Report inspectProjected(long maximumProjectionBytes) {
        projection(maximumProjectionBytes);
        long handle = enter();
        try {
            return inspectProjectedValue(handle, maximumProjectionBytes);
        } finally {
            leave();
        }
    }
    private static void projection(long value) {
        if (value < 0)
            throw new IllegalArgumentException("Negative catalogue projection quota");
    }
    public Build share(long maximumHandleBytes) {
        if (maximumHandleBytes < 0)
            throw new IllegalArgumentException("Negative catalogue capture quota");
        long handle = enter();
        try {
            return shareValue(handle, maximumHandleBytes);
        } finally {
            leave();
        }
    }
    public Report inspect() {
        long handle = enter();
        try {
            return inspectValue(handle);
        } finally {
            leave();
        }
    }
    public Read entry(long index, InspectionLimits limits) { return read(index, null, limits); }
    public Read find(String key, InspectionLimits limits) {
        return read(0, Objects.requireNonNull(key), limits);
    }
    private Read read(long index, String key, InspectionLimits limits) {
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return readValue(handle, index, key, limits.maximumKeyBytes(),
                             limits.maximumDurations(), limits.maximumWireBytes());
        } finally {
            leave();
        }
    }
    public NativeSelection.Build select(List<String> keys, List<Patch> patches,
                                        NativeSelection.Limits limits) {
        return NativeSelection.create(this, keys, patches, limits);
    }
    public MovementModel.Build model(String key, MovementModel.CaptureLimits limits) {
        Objects.requireNonNull(key);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return modelValue(handle, key, limits.maximumKeyBytes(), limits.maximumHandleBytes(),
                              limits.maximumWireBytes());
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native Build createValue(NativeCatalogue base, Revision revision,
                                            List<Entry> added, List<Entry> replaced, Limits limits);
    private static native Build createProjectedValue(NativeCatalogue base, Revision revision,
                                                     List<Entry> added, List<Entry> replaced,
                                                     Limits limits, long maximumProjectionBytes);
    private static native Build shareProjectedValue(long handle, long maximumHandleBytes,
                                                    long maximumProjectionBytes);
    private static native Report inspectProjectedValue(long handle, long maximumProjectionBytes);
    private static native Build shareValue(long handle, long maximumHandleBytes);
    private static native Report inspectValue(long handle);
    private static native CatalogueControls controlsValue();
    private static native Read readValue(long handle, long index, String key, long maximumKeyBytes,
                                         long maximumDurations, long maximumWireBytes);
    private static native MovementModel.Build modelValue(long handle, String key,
                                                         long maximumKeyBytes,
                                                         long maximumHandleBytes,
                                                         long maximumWireBytes);
    private static native void destroyValue(long handle);
}
