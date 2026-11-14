// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement.catalogue;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.movement.NativeModel.CreationLimits;
import rgn.internal.jni.support.NativeOwner;
import rgn.movement.MovementModel;
import rgn.movement.catalogue.MovementCatalogue.Patch;
import rgn.movement.catalogue.MovementCatalogue.SelectionLimits;
import rgn.movement.catalogue.MovementCatalogue.PatchInfo;
import rgn.navigation.configuration.ConfigurationIssue;
import rgn.support.Status;

/** Actual C++ setup snapshot. Public selection/profile migration remains atomic with consumers. */
public final class NativeSelection extends NativeOwner {
    public record
        Limits(long maximumItems, long maximumKeyBytes, long maximumDurations, long maximumBytes,
               long conversionBytes, long work, long maximumHandleBytes) {
        public Limits {
            if (maximumItems < 0 || maximumKeyBytes < 0 || maximumDurations < 0 ||
                maximumBytes < 0 || conversionBytes < 0 || work < 0 || maximumHandleBytes < 0)
                throw new IllegalArgumentException("Negative selection quota");
        }
    }
    public record Statistics(long nativeWork, long items, long keyBytes, long durations,
                             long residentBytes, long peakBytes, long quotaControlBytes, long work,
                             long conversionPeakBytes, long handleBytes) {}
    public record Report(Status status, ConfigurationIssue issue, Statistics statistics) {}
    public record Build(Report report, Optional<NativeSelection> selection) {}
    public record Values(List<String> keys, List<PatchInfo> patches) {
        public Values {
            keys = List.copyOf(keys);
            patches = List.copyOf(patches);
        }
    }
    public record Read(Status status, Optional<Values> values) {}
    private NativeSelection(long handle) { super(handle); }
    public static Build create(NativeCatalogue catalogue, List<String> keys, List<Patch> patches,
                               Limits limits) {
        return createValue(Objects.requireNonNull(catalogue), Objects.requireNonNull(keys),
                           Objects.requireNonNull(patches), Objects.requireNonNull(limits));
    }
    /** Setup syntax only: no catalogue membership resolution or native snapshot capture. */
    public static Status validateSetup(List<String> keys, List<Patch> patches,
                                       SelectionLimits limits) {
        return validateSetupValue(Objects.requireNonNull(keys), Objects.requireNonNull(patches),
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
    public Report inspect() {
        long handle = enter();
        try {
            return inspectValue(handle);
        } finally {
            leave();
        }
    }
    /** Aggregate raw-key bytes and duration count; JVM/allocator metadata is separate. */
    public Read read(long maximumKeyBytes, long maximumDurations) {
        nonnegative(maximumKeyBytes);
        nonnegative(maximumDurations);
        long handle = enter();
        try {
            return readValue(handle, maximumKeyBytes, maximumDurations);
        } finally {
            leave();
        }
    }
    /** Raw patch definition only. Objective/generation resolution belongs to the profile builder. */
    public MovementModel.Build definitionModel(long patchIndex, CreationLimits limits) {
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return definitionModelValue(handle, patchIndex, limits);
        } finally {
            leave();
        }
    }
    private static void nonnegative(long value) {
        if (value < 0)
            throw new IllegalArgumentException("Negative selection quota");
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native Status validateSetupValue(List<String> keys, List<Patch> patches,
                                                    SelectionLimits limits);
    private static native Build createValue(NativeCatalogue catalogue, List<String> keys,
                                            List<Patch> patches, Limits limits);
    private static native Build shareValue(long handle, long maximumHandleBytes);
    private static native Report inspectValue(long handle);
    private static native Read readValue(long handle, long maximumKeyBytes, long maximumDurations);
    private static native MovementModel.Build definitionModelValue(long handle, long patchIndex,
                                                                   CreationLimits limits);
    private static native void destroyValue(long handle);
}
