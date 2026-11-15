// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement;

import java.util.Objects;
import rgn.internal.jni.support.NativeOwner;
import rgn.movement.MovementModel;
import rgn.movement.MovementWorld;
import rgn.movement.preparation.PreparedMovement;

/** Direct native preparation owner, awaiting the coordinated public-factory migration. */
public final class NativePrepared extends NativeOwner implements PreparedMovement {
    public record Limits(long maximumHandleBytes, long scratchBytes, long work) {
        public Limits {
            if (maximumHandleBytes < 0 || scratchBytes < 0 || work < 0)
                throw new IllegalArgumentException("Negative native preparation limit");
        }
    }
    private NativePrepared(long handle) { super(handle); }
    public static PreparedControls controls() { return controlsValue(); }
    public static Result prepare(MovementModel model, MovementModel.Request request, Checks checks,
                                 Limits limits, MovementWorld world) {
        Objects.requireNonNull(request);
        Objects.requireNonNull(checks);
        Objects.requireNonNull(limits);
        Objects.requireNonNull(world);
        return prepareValue(NativeModel.require(model), request, checks, limits, world);
    }
    @Override
    public Report inspect(long maximumWireBytes) {
        if (maximumWireBytes < 0)
            throw new IllegalArgumentException("Negative result quota");
        long handle = enter();
        try {
            return inspectValue(handle);
        } finally {
            leave();
        }
    }
    @Override
    public Sampling sample(double elapsed, SamplingLimits limits) {
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return sampleValue(handle, elapsed, limits.work(), limits.scratchBytes());
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native Result prepareValue(NativeModel model, MovementModel.Request request,
                                              Checks checks, Limits limits, MovementWorld world);
    private static native Report inspectValue(long handle);
    private static native Sampling sampleValue(long handle, double elapsed, long work,
                                               long scratch);
    private static native void destroyValue(long handle);
    private static native PreparedControls controlsValue();
}
