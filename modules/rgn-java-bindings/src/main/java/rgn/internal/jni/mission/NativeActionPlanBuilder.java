// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.mission;

import java.lang.annotation.Native;
import java.util.Objects;
import rgn.internal.jni.support.NativeOwner;
import rgn.mission.MissionAction.Id;
import rgn.mission.MissionAction.Resource;
import rgn.mission.MissionAction.Schema;
import rgn.mission.MissionActionPlan.Build;
import rgn.mission.MissionActionPlan.Builder;
import rgn.mission.MissionActionPlan.Limits;
import rgn.mission.MissionValue;

public final class NativeActionPlanBuilder extends NativeOwner implements Builder {
    @Native private static final int SEQUENCE = 0, PARALLEL = 1, INVOKE = 2, END = 3;

    private NativeActionPlanBuilder(long handle) { super(handle); }

    public static Builder create(Limits limits, long work, long maximumInputBytes) {
        Objects.requireNonNull(limits);
        if (work < 0 || maximumInputBytes < 0)
            throw new IllegalArgumentException("Negative action setup limit");
        return createValue(limits, work, maximumInputBytes);
    }

    @Override
    public Builder action(Schema schema, Resource... resources) {
        Objects.requireNonNull(schema);
        Objects.requireNonNull(resources);
        long handle = enter();
        try {
            actionValue(handle, schema, resources);
            return this;
        } finally {
            leave();
        }
    }

    private Builder append(int operation, long id, MissionValue input) {
        long handle = enter();
        try {
            appendValue(handle, operation, id, input);
            return this;
        } finally {
            leave();
        }
    }

    @Override public Builder sequence() { return append(SEQUENCE, 0, null); }
    @Override public Builder parallel() { return append(PARALLEL, 0, null); }
    @Override public Builder end() { return append(END, 0, null); }
    @Override
    public Builder invoke(Id action, MissionValue input) {
        return append(INVOKE, action.value(), Objects.requireNonNull(input));
    }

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

    private static native NativeActionPlanBuilder createValue(Limits limits, long work,
                                                             long maximumInputBytes);
    private static native void actionValue(long handle, Schema schema, Resource[] resources);
    private static native void appendValue(long handle, int operation, long id, MissionValue input);
    private static native Build buildValue(long handle);
    private static native void destroyValue(long handle);
}
