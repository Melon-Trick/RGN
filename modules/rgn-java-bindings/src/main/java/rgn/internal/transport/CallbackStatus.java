// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport;

import java.lang.foreign.MemorySegment;
import rgn.support.Status;

import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** Internal callback failure sink and work-result encoding; no movement authority. */
public interface CallbackStatus {
    int failed(Throwable error);

    static int outcome(Status status, long used, long available, MemorySegment work) {
        if (used < 0 || used > available) {
            return NativeStatus.encode(Status.WORK_LIMIT);
        }
        work.reinterpret(JAVA_LONG.byteSize()).set(JAVA_LONG, 0, used);
        return NativeStatus.encode(status);
    }
}
