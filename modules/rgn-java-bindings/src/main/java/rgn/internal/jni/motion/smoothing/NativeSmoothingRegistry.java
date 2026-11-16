// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.smoothing;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.jni.support.NativeOwner;
import rgn.motion.smoothing.SmoothingPass;
import rgn.motion.smoothing.SmoothingRegistry;
import rgn.support.Status;

/** Confined JNI owner for registered smoothing passes. */
public final class NativeSmoothingRegistry extends NativeOwner {
    public record Report(Status status, long strategies, long keyBytes, long logicalBytes,
                         long work, long wireBytes, long handleBytes) {}
    public record Build(Report report, Optional<NativeSmoothingRegistry> registry) {}
    private NativeSmoothingRegistry(long handle) { super(handle); }
    /** Actual fixed native control; does not allocate a registry or consume setup work. */
    public static long controlBytes() { return controlBytesValue(); }
    public static Build create(SmoothingRegistry.Limits limits, long maximumHandleBytes) {
        Objects.requireNonNull(limits);
        if (maximumHandleBytes < 0)
            throw new IllegalArgumentException("Negative handle cap");
        return createValue(limits, maximumHandleBytes);
    }
    public Report add(String key, SmoothingPass.Strategy strategy) {
        Objects.requireNonNull(key);
        Objects.requireNonNull(strategy);
        long handle = enter();
        try {
            return addValue(handle, key, strategy);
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
    @Override
    protected void destroy(long handle) {
        if (NativeRawQuery.ownerCallActive())
            throw new SmoothingRegistry.RegistryException(Status.REENTRANT);
        destroyValue(handle);
    }
    private static native Build createValue(SmoothingRegistry.Limits limits,
                                            long maximumHandleBytes);
    private static native long controlBytesValue();
    private static native Report addValue(long handle, String key, SmoothingPass.Strategy strategy);
    private static native Report inspectValue(long handle);
    private static native void destroyValue(long handle);
}
