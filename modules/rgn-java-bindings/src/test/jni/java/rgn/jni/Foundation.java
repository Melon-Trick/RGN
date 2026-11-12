// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.jni;

/** Internal JNI feasibility fixture, not a second public movement API. */
final class Foundation {
    static { System.load(System.getProperty("rgn.jni.library")); }
    private Foundation() {}

    interface Pose {
        long sample(long revision, long initial, long terminal, double elapsed, double duration,
                    Context context);
    }
    record Outcome(int status, double position, double velocity, long pose, long work, long peak) {}
    static final int READY = 0, REFUSED = 1, INVALID_INPUT = 3, WORK_LIMIT = 6, MEMORY_LIMIT = 7;

    static final class Model implements AutoCloseable {
        private final Thread owner = Thread.currentThread();
        private long handle;
        private boolean engaged;

        private Model(long value) {
            if (value == 0)
                throw new IllegalStateException("Missing native model");
            handle = value;
        }
        static Model create(Pose pose) { return new Model(createModel(pose)); }
        private void check() {
            if (Thread.currentThread() != owner || engaged || handle == 0)
                throw new IllegalStateException("Closed, engaged or wrong-thread owner");
        }
        Model share() {
            check();
            engaged = true;
            try {
                return new Model(shareModel(handle));
            } finally {
                engaged = false;
            }
        }
        Outcome evaluate(double elapsed, long work, long scratch) {
            check();
            engaged = true;
            try {
                return evaluateModel(handle, elapsed, work, scratch);
            } finally {
                engaged = false;
            }
        }
        @Override
        public void close() {
            if (Thread.currentThread() != owner || engaged)
                throw new IllegalStateException("Engaged or wrong-thread owner");
            if (handle != 0) {
                destroyModel(handle);
                handle = 0;
            }
        }
    }

    static final class Context {
        private final Thread owner = Thread.currentThread();
        private final long token;
        private boolean open = true;
        private Context(long value) { token = value; }
        private void check() {
            if (!open || Thread.currentThread() != owner)
                throw new IllegalStateException("Expired or wrong-thread context");
        }
        long remaining() {
            check();
            return remainingWork(token);
        }
        // Test-only bypass: independently exercise native token/thread guards.
        long nativeRemainingForProbe() { return remainingWork(token); }
        boolean consume(long credits) {
            check();
            if (credits < 0)
                throw new IllegalArgumentException("Negative credits");
            return consumeWork(token, credits);
        }
        Scratch allocate(int bytes, int alignment) {
            check();
            if (bytes < 0 || alignment <= 0 || (alignment & (alignment - 1)) != 0)
                throw new IllegalArgumentException("Invalid allocation");
            int block = allocateScratch(token, bytes, alignment);
            return block < 0 ? null : new Scratch(this, block, bytes);
        }
    }
    static final class Scratch {
        private final Context context;
        private final int block;
        private final int length;
        private Scratch(Context value, int index, int bytes) {
            context = value;
            block = index;
            length = bytes;
        }
        private void check(int offset) {
            context.check();
            if (offset < 0 || offset >= length)
                throw new IndexOutOfBoundsException(offset);
        }
        byte get(int offset) {
            check(offset);
            return (byte)accessScratch(context.token, block, offset, false, (byte)0);
        }
        void put(int offset, byte value) {
            check(offset);
            accessScratch(context.token, block, offset, true, value);
        }
    }
    // Called only by the native MovementPoseSampler. A Java object never owns a native scope.
    private static long dispatch(Pose callback, long revision, long initial, long terminal,
                                 double elapsed, double duration, long token) {
        var context = new Context(token);
        try {
            return callback.sample(revision, initial, terminal, elapsed, duration, context);
        } finally {
            context.open = false;
        }
    }
    static native int liveCallbacks();
    private static native long createModel(Pose callback);
    private static native long shareModel(long handle);
    private static native void destroyModel(long handle);
    private static native Outcome evaluateModel(long handle, double elapsed, long work,
                                                long scratch);
    private static native long remainingWork(long token);
    private static native boolean consumeWork(long token, long credits);
    private static native int allocateScratch(long token, int bytes, int alignment);
    private static native int accessScratch(long token, int block, int offset, boolean write,
                                            byte value);
}
