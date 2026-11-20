// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.mission;

import java.util.Objects;
import rgn.internal.jni.support.NativeOwner;
import rgn.mission.MissionAction;
import rgn.mission.MissionAction.Scope;
import rgn.mission.MissionActionPlan;

public final class NativeActionPlan extends NativeOwner implements MissionActionPlan {
    private NativeActionPlan(long handle) { super(handle); }

    @Override
    public Open open(Scope scope, MissionAction.Limits limits, long work) {
        Objects.requireNonNull(scope);
        Objects.requireNonNull(limits);
        if (work < 0)
            throw new IllegalArgumentException("Negative action opening work");
        long handle = enter();
        try {
            return openValue(handle, scope, limits, work);
        } finally {
            leave();
        }
    }

    @Override
    protected void destroy(long handle) { destroyValue(handle); }

    private static native Open openValue(long handle, Scope scope, MissionAction.Limits limits,
                                        long work);
    private static native void destroyValue(long handle);
}
