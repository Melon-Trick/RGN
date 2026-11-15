// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.support;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import rgn.support.QueryContext;

/** JNI-borrowed native grant. Memory access uses scoped segments, never Linker or per-byte JNI. */
public final class NativeQueryContext implements QueryContext, AutoCloseable {
    /** Internal dispatch marker; meaningful only with a real latched native allocation failure. */
    public static final class ResourceRefusal extends IllegalStateException {
        private ResourceRefusal() { super("Native scratch allocation refused"); }
    }
    private final Thread owner = Thread.currentThread();
    private final Arena views = Arena.ofConfined();
    private final long token;

    private NativeQueryContext(long token) {
        if (token <= 0) {
            views.close();
            throw new IllegalArgumentException("Invalid native context identity");
        }
        this.token = token;
    }
    public static NativeQueryContext open(long token) { return new NativeQueryContext(token); }
    private void active() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("Native query belongs to another thread");
        if (!views.scope().isAlive())
            throw new IllegalStateException("Native query has ended");
    }
    /** Checked identity for other callback-local JNI views, never a public address. */
    public long token() {
        active();
        return token;
    }
    public boolean availableOnOwnerThread() {
        return Thread.currentThread() == owner && views.scope().isAlive();
    }
    @Override
    public long remainingWork() {
        active();
        return remaining(token);
    }
    @Override
    public boolean consume(long credits) {
        active();
        if (credits < 0)
            throw new IllegalArgumentException("Negative credits");
        return consumeCredits(token, credits);
    }
    @Override
    public MemorySegment allocate(long bytes, long alignment) {
        active();
        if (bytes <= 0 || alignment <= 0 || (alignment & (alignment - 1)) != 0)
            throw new IllegalArgumentException("Invalid scratch size/alignment");
        long address = allocateScratch(token, bytes, alignment);
        if (address == 0)
            throw new ResourceRefusal();
        // No cleanup callback: C++ owns/reclaims the allocation AFTER this arena
        // closes. reinterpret creates the checked borrowed view, not an allocation.
        return MemorySegment.ofAddress(address).reinterpret(bytes, views, null);
    }
    @Override
    public void close() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("Native query belongs to another thread");
        if (views.scope().isAlive())
            views.close();
    }
    private static native long remaining(long token);
    private static native boolean consumeCredits(long token, long credits);
    private static native long allocateScratch(long token, long bytes, long alignment);
}
