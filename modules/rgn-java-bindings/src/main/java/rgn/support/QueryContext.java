// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.support;

import java.lang.foreign.MemorySegment;

/** Borrowed synchronous work/scratch context. Owner-thread only; all views expire on return.
 * Native credits remain cumulative. Host/VM allocations are outside native scratch accounting. */
public interface QueryContext {
    long remainingWork();
    boolean consume(long credits);
    /** Do not retain this view or forge an unscoped alias. */
    MemorySegment allocate(long bytes, long alignment);
}
