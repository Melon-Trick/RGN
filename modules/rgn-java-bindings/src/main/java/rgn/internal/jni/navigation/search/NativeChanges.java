// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.search;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.support.NativeOwner;
import rgn.navigation.search.SearchChanges.Phase;
import rgn.support.Revision;
import rgn.support.Status;

/** Actual immutable C++ SearchChangeSet. No per-agent graph/delta copy. */
public final class NativeChanges extends NativeOwner {
    public record Limits(long maximumInputStates, long inputBytes, long maximumBytes, long work,
                         long maximumHandleBytes) {
        public Limits {
            if (maximumInputStates < 0 || inputBytes < 0 || maximumBytes < 0 || work < 0 ||
                maximumHandleBytes < 0)
                throw new IllegalArgumentException("Negative change limit");
        }
    }
    public record Statistics(long work, long inputStates, long changedStates, long residentBytes,
                             long peakBytes, long quotaControlBytes) {}
    public record Info(Revision from, Revision to, Statistics statistics) {}
    public record Report(Status status, Phase phase, long work, long conversionPeakBytes,
                         long handleBytes, Optional<Statistics> statistics) {}
    public record Build(Report report, Optional<NativeChanges> changes) {}
    public record Page(Status status, long work, long[] states) {}
    private NativeChanges(long handle) { super(handle); }
    public static Build create(Revision from, Revision to, long[] states, Limits limits) {
        return createValue(Objects.requireNonNull(from), Objects.requireNonNull(to),
                           Objects.requireNonNull(states), Objects.requireNonNull(limits));
    }
    public Info inspect() {
        long handle = enter();
        try {
            return inspectValue(handle);
        } finally {
            leave();
        }
    }
    public Build share(long maximumHandleBytes) {
        if (maximumHandleBytes < 0)
            throw new IllegalArgumentException("Negative change peer limit");
        long handle = enter();
        try {
            return shareValue(handle, maximumHandleBytes);
        } finally {
            leave();
        }
    }
    /** Whole bounded page or empty refusal; work/output payload only, JVM overhead excluded. */
    public Page states(long begin, int count, long work, long maximumOutputBytes) {
        if (begin < 0 || count < 0 || work < 0 || maximumOutputBytes < 0)
            throw new IllegalArgumentException("Negative change page limit");
        long handle = enter();
        try {
            return statesValue(handle, begin, count, work, maximumOutputBytes);
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native Build createValue(Revision from, Revision to, long[] states,
                                            Limits limits);
    private static native Info inspectValue(long handle);
    private static native Build shareValue(long handle, long maximumHandleBytes);
    private static native Page statesValue(long handle, long begin, int count, long work,
                                           long maximumOutputBytes);
    private static native void destroyValue(long handle);
}
