// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.mission;

import java.util.Objects;
import java.util.OptionalLong;
import rgn.internal.jni.support.NativeOwner;
import rgn.mission.MissionInstance;
import rgn.mission.StateMachine;

public final class NativeStateMachine extends NativeOwner implements StateMachine {
    private NativeStateMachine(long handle) { super(handle); }

    @Override
    public long revision() {
        long handle = enter();
        try {
            return revisionValue(handle);
        } finally {
            leave();
        }
    }

    @Override
    public Open open(MissionInstance.Limits limits, long work, long startNanos,
                     OptionalLong actionOwner) {
        Objects.requireNonNull(limits);
        Objects.requireNonNull(actionOwner);
        if (work < 0)
            throw new IllegalArgumentException("Negative mission opening work");
        long handle = enter();
        try {
            return openValue(handle, limits, work, startNanos,
                             actionOwner.isPresent(), actionOwner.orElse(0));
        } finally {
            leave();
        }
    }

    @Override
    protected void destroy(long handle) { destroyValue(handle); }

    private static native long revisionValue(long handle);
    private static native Open openValue(long handle, MissionInstance.Limits limits, long work,
                                        long timeNanos, boolean hasActionOwner, long actionOwner);
    private static native void destroyValue(long handle);
}
