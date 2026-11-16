// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport;

import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;

/** Logical payload cap, excluding allocator padding/metadata and fixed JDK upcall controls. */
public final class PayloadAllocator implements SegmentAllocator {
    private final SegmentAllocator allocator;
    private final long maximum;
    private long used;
    public PayloadAllocator(SegmentAllocator allocator, long maximum) {
        this.allocator = allocator;
        this.maximum = maximum;
    }
    public long used() { return used; }
    private void require(long bytes) {
        if (bytes < 0 || bytes > maximum - used)
            throw BindingFailures.inputLimit();
    }
    /** Account descriptors allocated in a different arena against the same limit. */
    public void charge(long bytes) {
        require(bytes);
        used += bytes;
    }
    @Override
    public MemorySegment allocate(long bytes, long alignment) {
        require(bytes);
        var value = allocator.allocate(bytes, alignment);
        used += bytes;
        return value;
    }
}
