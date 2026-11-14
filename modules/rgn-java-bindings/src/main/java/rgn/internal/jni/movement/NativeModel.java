// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement;

import java.util.Objects;
import rgn.internal.jni.support.NativeOwner;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementDescription;
import rgn.movement.MovementModel;
import rgn.movement.MovementPoseSampler;
import rgn.movement.SampledMovement;
import rgn.support.Revision;

/** Direct JNI owner under integration. Public factories switch with their capture graph. */
public sealed class NativeModel
    extends NativeOwner implements MovementModel permits NativeModel.Hosted {
    /** Real native limits. No C layout/wire budget is fabricated for JNI records. */
    public record CreationLimits(long maximumBytes, long maximumHandleBytes, long conversionBytes,
                                 long work) {
        public CreationLimits {
            if (maximumBytes < 0 || maximumHandleBytes < 0 || conversionBytes < 0 || work < 0)
                throw new IllegalArgumentException("Negative native model limit");
        }
    }
    public static ModelControls controls() { return controlsValue(); }
    public boolean captured() {
        long handle = enter();
        try {
            return capturedValue(handle);
        } finally {
            leave();
        }
    }
    private final Info facts;
    private final long retainedBytes;
    private NativeModel(long handle, Info facts, long retainedBytes) {
        super(handle);
        this.facts = Objects.requireNonNull(facts);
        this.retainedBytes = retainedBytes;
    }
    private static final class Hosted extends NativeModel implements HostMovementModel {
        private Hosted(long handle, Info facts, long retainedBytes) {
            super(handle, facts, retainedBytes);
        }
        @Override
        public long retainedBytes() {
            return super.retainedBytes;
        }
    }
    public static Build declared(Revision revision, MovementDescription description,
                                 MovementPoseSampler sampler, CreationLimits limits) {
        return declaredValue(Objects.requireNonNull(revision), Objects.requireNonNull(description),
                             sampler, Objects.requireNonNull(limits));
    }
    public static HostMovementModel hosted(Revision revision, boolean passive, long maximumBytes,
                                           HostMovementModel.Callbacks callbacks,
                                           HostMovementModel.Capabilities capabilities) {
        if (maximumBytes < 0)
            throw new IllegalArgumentException("Negative native model limit");
        return hostedValue(Objects.requireNonNull(revision), passive, maximumBytes,
                           Objects.requireNonNull(callbacks), Objects.requireNonNull(capabilities));
    }
    public static Build sampled(Revision world, long body, SampledMovement trace,
                                CreationLimits limits) {
        return sampledValue(Objects.requireNonNull(world), body, Objects.requireNonNull(trace),
                            Objects.requireNonNull(limits));
    }
    public Build share(long maximumHandleBytes) {
        if (maximumHandleBytes < 0)
            throw new IllegalArgumentException("Negative model capture limit");
        long handle = enter();
        try {
            return shareValue(handle, maximumHandleBytes);
        } finally {
            leave();
        }
    }
    static NativeModel require(MovementModel model) {
        if (Objects.requireNonNull(model) instanceof BoundModel bound)
            return bound.ownerValue();
        if (!(model instanceof NativeModel nativeModel))
            throw new IllegalArgumentException(
                "Direct JNI movement owner required during migration");
        return nativeModel;
    }
    @Override
    public final Info info() {
        return facts;
    }
    @Override
    protected final void destroy(long handle) {
        destroyValue(handle);
    }
    private static native ModelControls controlsValue();
    private static native boolean capturedValue(long handle);
    private static native Build declaredValue(Revision revision, MovementDescription description,
                                              MovementPoseSampler sampler, CreationLimits limits);
    private static native HostMovementModel
    hostedValue(Revision revision, boolean passive, long maximumBytes,
                HostMovementModel.Callbacks callbacks, HostMovementModel.Capabilities capabilities);
    private static native Build sampledValue(Revision world, long body, SampledMovement trace,
                                             CreationLimits limits);
    private static native Build shareValue(long handle, long maximumHandleBytes);
    private static native void destroyValue(long handle);
}
