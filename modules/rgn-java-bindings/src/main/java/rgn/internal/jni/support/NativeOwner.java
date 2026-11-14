// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.support;

/** Confined JNI peer protocol. Subclasses own the typed native operation, never public pointers. */
public abstract class NativeOwner implements AutoCloseable {
    /** Borrowed views reuse this owner's exact checks; they own no peer or cleanup state. */
    public abstract static class View {
        private final NativeOwner parent;
        protected View(NativeOwner parent) {
            if (parent == null)
                throw new NullPointerException("Missing native parent");
            this.parent = parent;
        }
        protected final long enter() { return parent.enter(); }
        protected final void leave() { parent.leave(); }
    }

    private final Thread owner = Thread.currentThread();
    private long handle;
    private boolean engaged;

    protected NativeOwner(long handle) {
        if (handle == 0)
            throw new IllegalStateException("Missing native owner");
        this.handle = handle;
    }
    private void requireOwner() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("Native owner belongs to another thread");
    }
    protected final long enter() {
        long value = peerValue();
        engaged = true;
        return value;
    }
    /** JNI-only synchronous capture under Call/invoke, never a retained Java loan. */
    private final long peerValue() {
        requireOwner();
        if (handle == 0 || engaged)
            throw new IllegalStateException("Native owner is closed or engaged");
        return handle;
    }
    /** Successful check: O(1) time, no allocation or additional retained state/handle exposure.
     * This grants no loan: native consumers still capture/recheck through readPeer/Call.
     * Rejection allocates an exception/stack trace (depth-dependent); native work,
     * global reentrance checks and VM costs are separate. */
    public final void checkOpen() { peerValue(); }
    protected final void leave() {
        requireOwner();
        if (!engaged)
            throw new IllegalStateException("Native owner call has ended");
        engaged = false;
    }
    /** Destroy consumes the handle only on normal return. Mandatory retirement callbacks must
     * contain their failures before freeing the peer; they cannot reenter owner operations. */
    protected abstract void destroy(long handle);
    @Override
    public final void close() {
        requireOwner();
        if (handle == 0)
            return;
        long address = enter();
        try {
            destroy(address);
            handle = 0;
        } finally {
            leave();
        }
    }
}
