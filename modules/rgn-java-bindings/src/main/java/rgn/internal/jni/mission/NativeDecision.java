// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.mission;

import java.util.Objects;
import rgn.internal.jni.support.NativeOwner;
import rgn.mission.MissionCondition.Source;
import rgn.mission.MissionDecision;

public final class NativeDecision extends NativeOwner implements MissionDecision {
    private NativeDecision(long handle) { super(handle); }

    @Override
    public Selection select(Source source, long work, long maximumScratchBytes) {
        Objects.requireNonNull(source);
        if (work < 0 || maximumScratchBytes < 0)
            throw new IllegalArgumentException("Negative decision evaluation limit");
        long handle = enter();
        try {
            return selectValue(handle, source, work, maximumScratchBytes);
        } finally {
            leave();
        }
    }

    @Override
    protected void destroy(long handle) { destroyValue(handle); }

    private static native Selection selectValue(long handle, Source source, long work,
                                                long maximumScratchBytes);
    private static native void destroyValue(long handle);
}
