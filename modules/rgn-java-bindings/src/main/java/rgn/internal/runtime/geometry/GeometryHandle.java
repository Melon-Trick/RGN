// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.geometry;

import java.lang.foreign.MemorySegment;
import java.lang.ref.Reference;
import java.util.function.ToIntFunction;
import rgn.geometry.GeometryException;
import rgn.internal.transport.NativeStatus;
import rgn.support.Status;

/** Shared confined borrow mechanics for the two geometry roles; no native ownership duplication. */
public final class GeometryHandle implements AutoCloseable {
    private final Thread owner = Thread.currentThread();
    private final ToIntFunction<MemorySegment> destroy;
    private MemorySegment handle;
    private boolean busy;
    GeometryHandle(MemorySegment handle, ToIntFunction<MemorySegment> destroy) {
        this.handle = handle;
        this.destroy = destroy;
    }
    private void requireOwner() {
        if (Thread.currentThread() != owner)
            throw new GeometryException(Status.WRONG_THREAD);
    }
    Borrow borrow() {
        requireOwner();
        if (handle.address() == 0)
            throw new IllegalStateException("Geometry is closed");
        if (busy)
            throw new GeometryException(Status.REENTRANT);
        var result = new Borrow(this);
        busy = true;
        return result;
    }
    @Override
    public void close() {
        requireOwner();
        if (handle.address() == 0)
            return;
        if (busy)
            throw new GeometryException(Status.REENTRANT);
        var status = NativeStatus.decode(destroy.applyAsInt(handle));
        if (status != Status.READY)
            throw new GeometryException(status);
        handle = MemorySegment.NULL;
    }
    public static final class Borrow implements AutoCloseable {
        private GeometryHandle root;
        private Borrow(GeometryHandle root) { this.root = root; }
        public MemorySegment handle() {
            if (root == null)
                throw new IllegalStateException("Geometry borrow is closed");
            root.requireOwner();
            return root.handle;
        }
        @Override
        public void close() {
            if (root == null)
                return;
            root.requireOwner();
            root.busy = false;
            Reference.reachabilityFence(root);
            root = null;
        }
    }
}
