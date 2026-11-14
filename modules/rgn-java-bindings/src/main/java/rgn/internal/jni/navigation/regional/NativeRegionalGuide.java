// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.regional;

import java.util.Optional;
import java.util.Objects;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.jni.navigation.search.RawValues;
import rgn.internal.jni.support.NativeOwner;
import rgn.support.Status;

/** Immutable native found path, captured once. No query or execution grant is retained. */
public final class NativeRegionalGuide extends NativeOwner {
    public record Limits(long maximumBytes, long maximumControlBytes, long maximumCallbackBytes) {
        public Limits {
            if (maximumBytes < 0 || maximumControlBytes < 0 || maximumCallbackBytes < 0)
                throw new IllegalArgumentException("Negative regional guide limit");
        }
    }
    public record Report(Status status, long work, long controlBytes, long residentBytes,
                         long peakBytes, Optional<Throwable> failure) {}
    public record Build(Report report, Optional<NativeRegionalGuide> guide) {}
    public record Info(RawValues.Search search, long terminal, long residentBytes, long peakBytes) {
    }
    private NativeRegionalGuide(long handle) { super(handle); }
    /** Uses the original static query's grant; its source must be this exact topology object. */
    public static Build capture(NativeRawQuery query, NativeRegionalWorld.Topology source,
                                Limits limits) {
        return captureValue(Objects.requireNonNull(query), Objects.requireNonNull(source),
                            Objects.requireNonNull(limits));
    }
    private static native Build captureValue(NativeRawQuery query,
                                             NativeRegionalWorld.Topology source, Limits limits);
    public static long controlBytes() { return controlBytesValue(); }
    public Info inspect() {
        long handle = enter();
        try {
            return inspectValue(handle);
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native long controlBytesValue();
    private static native Info inspectValue(long handle);
    private static native void destroyValue(long handle);
}
