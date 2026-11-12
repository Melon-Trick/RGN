// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.jni;

import rgn.internal.jni.support.NativeOwner;
import rgn.movement.HostMovementModel.Callbacks;
import rgn.movement.HostMovementModel.Capabilities;
import rgn.movement.MovementPoseSampler;

/** Internal feasibility consumer of the real JNI support, not a second public movement API. */
final class Foundation {
    static { System.load(System.getProperty("rgn.jni.library")); }
    private Foundation() {}

    record Outcome(int status, double position, double velocity, long pose, long work, long peak) {}
    static final int READY = 0, REFUSED = 1, INVALID_INPUT = 3, WORK_LIMIT = 6, MEMORY_LIMIT = 7;

    static final class Model extends NativeOwner {
        static Error publicationFailure;
        private Model(long value) {
            super(value);
            if (publicationFailure != null)
                throw publicationFailure;
        }
        static Model create(MovementPoseSampler pose) { return createModel(pose, 16384); }
        static Model create(MovementPoseSampler pose, long bytes) {
            return createModel(pose, bytes);
        }
        static Model hosted(Callbacks callbacks, Capabilities capabilities) {
            return createHost(callbacks, capabilities, 16384);
        }
        Model share() {
            long handle = enter();
            try {
                return shareModel(handle);
            } finally {
                leave();
            }
        }
        long retainedBytes() {
            long handle = enter();
            try {
                return modelBytes(handle);
            } finally {
                leave();
            }
        }
        boolean capabilities() {
            long handle = enter();
            try {
                return modelCapabilities(handle);
            } finally {
                leave();
            }
        }
        Outcome evaluate(double elapsed, long work, long scratch) {
            long handle = enter();
            try {
                return evaluateModel(handle, elapsed, work, scratch, 0);
            } finally {
                leave();
            }
        }
        Outcome evaluateWorld(int mode) {
            long handle = enter();
            try {
                return evaluateModel(handle, 1, 10000, 65536, mode);
            } finally {
                leave();
            }
        }
        @Override
        protected void destroy(long handle) {
            destroyModel(handle);
        }
    }
    static native int liveReferences();
    static native long echoValue(long value);
    static native boolean reenterForProbe();
    static native long currentTokenForProbe();
    static native long probeRemaining(long token);
    static native boolean verifyWorkerRelease();
    static native boolean verifyLocalFrames(int iterations);
    static native boolean verifyNestedScopes();
    private static native Model createModel(MovementPoseSampler callback, long maximumBytes);
    private static native Model createHost(Callbacks callback, Capabilities capabilities,
                                           long maximumBytes);
    private static native Model shareModel(long handle);
    private static native long modelBytes(long handle);
    private static native boolean modelCapabilities(long handle);
    private static native void destroyModel(long handle);
    private static native Outcome evaluateModel(long handle, double elapsed, long work,
                                                long scratch, int worldMode);
}
