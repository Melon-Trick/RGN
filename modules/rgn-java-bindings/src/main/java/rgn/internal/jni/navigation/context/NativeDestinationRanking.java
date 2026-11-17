// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.context;

import java.util.Arrays;
import java.util.Collections;
import java.util.List;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.support.NativeOwner;
import rgn.navigation.context.DestinationRanking.Entry;
import rgn.navigation.context.DestinationRanking.Report;
import rgn.support.Revision;
import rgn.support.Status;

final class NativeDestinationRanking extends NativeOwner {
    record Build(Status status, Report report, NativeDestinationRanking ranking,
                 List<Entry> entries, Throwable failure) {
        // The JNI array is private to this result. Wrap its C references in
        // O(1) time/space without another C-entry copy or Java sort.
        private Build(Status status, Report report, NativeDestinationRanking ranking,
                      Entry[] entries, Throwable failure) {
            this(status, report, ranking,
                 entries == null ? List.of() : Collections.unmodifiableList(Arrays.asList(entries)),
                 failure);
        }
    }

    private NativeDestinationRanking(long handle) { super(handle); }
    NativePlan.Build open(long id, Revision revision) {
        long handle = enter();
        try {
            return openValue(handle, id, revision);
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native NativePlan.Build openValue(long handle, long id, Revision revision);
    private static native void destroyValue(long handle);
}
