// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.mission;

import java.lang.annotation.Native;
import java.util.Objects;
import rgn.internal.jni.support.NativeOwner;
import rgn.mission.MissionCondition.Build;
import rgn.mission.MissionCondition.Builder;
import rgn.mission.MissionCondition.Limits;
import rgn.mission.MissionCondition.Predicate;

public final class NativeConditionBuilder extends NativeOwner implements Builder {
    @Native private static final int TEST = 0, ALL = 1, ANY = 2, NOT = 3,
                                     XOR = 4, EXACTLY_ONE = 5, END = 6;

    private NativeConditionBuilder(long handle) { super(handle); }

    public static Builder create(Limits limits, long work) {
        Objects.requireNonNull(limits);
        if (work < 0)
            throw new IllegalArgumentException("Negative condition setup work");
        return createValue(limits.maximumNodes(), limits.maximumDepth(), limits.maximumBytes(), work);
    }

    private Builder append(int operation, long predicate) {
        long handle = enter();
        try {
            appendValue(handle, operation, predicate);
            return this;
        } finally {
            leave();
        }
    }

    @Override public Builder all() { return append(ALL, 0); }
    @Override public Builder any() { return append(ANY, 0); }
    @Override public Builder negate() { return append(NOT, 0); }
    @Override public Builder exclusiveOr() { return append(XOR, 0); }
    @Override public Builder exactlyOne() { return append(EXACTLY_ONE, 0); }
    @Override public Builder test(Predicate predicate) { return append(TEST, predicate.value()); }
    @Override public Builder end() { return append(END, 0); }

    @Override
    public Build build() {
        long handle = enter();
        try {
            return buildValue(handle);
        } finally {
            leave();
        }
    }

    @Override
    protected void destroy(long handle) { destroyValue(handle); }

    private static native NativeConditionBuilder createValue(long nodes, long depth, long bytes,
                                                             long work);
    private static native void appendValue(long handle, int operation, long predicate);
    private static native Build buildValue(long handle);
    private static native void destroyValue(long handle);
}
