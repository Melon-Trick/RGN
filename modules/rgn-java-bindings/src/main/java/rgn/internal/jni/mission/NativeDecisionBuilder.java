// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.mission;

import java.lang.annotation.Native;
import java.util.Objects;
import rgn.internal.jni.support.NativeOwner;
import rgn.mission.MissionCondition;
import rgn.mission.MissionDecision.Branch;
import rgn.mission.MissionDecision.Build;
import rgn.mission.MissionDecision.Builder;
import rgn.mission.MissionDecision.Limits;

public final class NativeDecisionBuilder extends NativeOwner implements Builder {
    @Native private static final int IF_THEN = 0, ELSE_IF = 1, OTHERWISE = 2, ON_UNKNOWN = 3;

    private NativeDecisionBuilder(long handle) { super(handle); }

    public static Builder create(Limits limits, long work) {
        Objects.requireNonNull(limits);
        if (work < 0)
            throw new IllegalArgumentException("Negative decision setup work");
        return createValue(limits.maximumBranches(), limits.maximumBytes(), work);
    }

    private Builder append(int operation, MissionCondition condition, Branch branch) {
        long handle = enter();
        try {
            appendValue(handle, operation, condition, branch.value());
            return this;
        } finally {
            leave();
        }
    }

    @Override
    public Builder ifThen(MissionCondition condition, Branch branch) {
        return append(IF_THEN, Objects.requireNonNull(condition), branch);
    }
    @Override
    public Builder elseIf(MissionCondition condition, Branch branch) {
        return append(ELSE_IF, Objects.requireNonNull(condition), branch);
    }
    @Override public Builder otherwise(Branch branch) { return append(OTHERWISE, null, branch); }
    @Override public Builder onUnknown(Branch branch) { return append(ON_UNKNOWN, null, branch); }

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

    private static native NativeDecisionBuilder createValue(long branches, long bytes, long work);
    private static native void appendValue(long handle, int operation, MissionCondition condition,
                                           long branch);
    private static native Build buildValue(long handle);
    private static native void destroyValue(long handle);
}
