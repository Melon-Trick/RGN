// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.mission;

import java.util.Objects;
import rgn.internal.jni.support.NativeOwner;
import rgn.mission.MissionCondition;

public final class NativeCondition extends NativeOwner implements MissionCondition {
    private NativeCondition(long handle) { super(handle); }

    @Override
    public Evaluation evaluate(Source source, long work, long maximumScratchBytes) {
        Objects.requireNonNull(source);
        if (work < 0 || maximumScratchBytes < 0)
            throw new IllegalArgumentException("Negative evaluation limit");
        long handle = enter();
        try {
            return evaluateValue(handle, source, work, maximumScratchBytes);
        } finally {
            leave();
        }
    }

    @Override
    protected void destroy(long handle) { destroyValue(handle); }

    private static native Evaluation evaluateValue(long handle, Source source, long work,
                                                   long maximumScratchBytes);
    private static native void destroyValue(long handle);
}
