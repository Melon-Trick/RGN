// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.jni;

import rgn.internal.jni.support.NativeOwner;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.support.QueryContext;

/** Internal feasibility consumer of the real JNI support, not a second public movement API. */
final class Foundation {
    static { System.load(System.getProperty("rgn.jni.library")); }
    private Foundation() {}

    interface Pose {
        long sample(long revision, long initial, long terminal, double elapsed, double duration,
                    QueryContext context);
    }
    record Outcome(int status, double position, double velocity, long pose, long work, long peak) {}
    static final int READY = 0, REFUSED = 1, INVALID_INPUT = 3, WORK_LIMIT = 6, MEMORY_LIMIT = 7;

    static final class Model extends NativeOwner {
        private Model(long value) { super(value); }
        static Model create(Pose pose) { return new Model(createModel(pose)); }
        Model share() {
            long handle = enter();
            try {
                return new Model(shareModel(handle));
            } finally {
                leave();
            }
        }
        Outcome evaluate(double elapsed, long work, long scratch) {
            long handle = enter();
            try {
                return evaluateModel(handle, elapsed, work, scratch);
            } finally {
                leave();
            }
        }
        @Override
        protected void destroy(long handle) {
            destroyModel(handle);
        }
    }
    private static long dispatch(Pose callback, long revision, long initial, long terminal,
                                 double elapsed, double duration, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return callback.sample(revision, initial, terminal, elapsed, duration, context);
        }
    }
    static native int liveCallbacks();
    static native long echoValue(long value);
    static native boolean reenterForProbe();
    static native long currentTokenForProbe();
    static native long probeRemaining(long token);
    static native boolean verifyWorkerRelease();
    static native boolean verifyLocalFrames(int iterations);
    static native boolean verifyNestedScopes();
    private static native long createModel(Pose callback);
    private static native long shareModel(long handle);
    private static native void destroyModel(long handle);
    private static native Outcome evaluateModel(long handle, double elapsed, long work,
                                                long scratch);
}
