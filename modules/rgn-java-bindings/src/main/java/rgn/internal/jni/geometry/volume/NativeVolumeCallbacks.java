// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.geometry.volume;

import java.util.Objects;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.geometry.volume.VolumeGeometry.Cell;
import rgn.geometry.volume.VolumeProvider;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.support.Revision;

/** Synchronous dispatch only; all validation and Volume ownership remain native. */
public final class NativeVolumeCallbacks extends NativeCallback {
    private NativeVolumeCallbacks() {}
    private static Revision revision(VolumeProvider provider) {
        return Objects.requireNonNull(provider.revision());
    }
    private static VolumeProvider.CellResult locate(VolumeProvider provider, Vec3 point,
                                                    long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(provider.locate(point, context));
        }
    }
    private static VolumeProvider.CellResult cell(VolumeProvider provider, long id, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(provider.cell(id, context));
        }
    }
    private static VolumeProvider.RegionResult classify(VolumeProvider provider, Bounds bounds,
                                                        long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(provider.classify(bounds, context));
        }
    }
    private static VolumeProvider.VisitResult visit(VolumeProvider provider, Bounds bounds,
                                                    long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(provider.visit(bounds, value -> {
                long active = context.token();
                return offer(active, Objects.requireNonNull(value));
            }, context));
        }
    }
    private static native boolean offer(long token, Cell value);
}
