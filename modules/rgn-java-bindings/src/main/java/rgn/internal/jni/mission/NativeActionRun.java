// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.mission;

import java.lang.annotation.Native;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.support.NativeOwner;
import rgn.mission.MissionAction.Phase;
import rgn.mission.MissionAction.Poll;
import rgn.mission.MissionAction.Receipt;
import rgn.mission.MissionAction.Statistics;
import rgn.mission.MissionActionRun;
import rgn.mission.MissionStatus;
import rgn.mission.MissionValue;

public final class NativeActionRun extends NativeOwner implements MissionActionRun {
    @Native private static final int RECEIVE = 0, CANCEL = 1, RESUME = 2;

    private NativeActionRun(long handle) { super(handle); }

    @Override
    public Poll next(long work) {
        requireNonnegative(work);
        long handle = enter();
        try {
            return nextValue(handle, work);
        } finally {
            leave();
        }
    }

    private MissionStatus change(int operation, Receipt receipt, long work) {
        requireNonnegative(work);
        long handle = enter();
        try {
            return changeValue(handle, operation, receipt, work);
        } finally {
            leave();
        }
    }

    @Override public MissionStatus receive(Receipt receipt, long work) {
        return change(RECEIVE, Objects.requireNonNull(receipt), work);
    }
    @Override public MissionStatus cancel(long work) { return change(CANCEL, null, work); }
    @Override public MissionStatus resume(long work) { return change(RESUME, null, work); }

    @Override
    public Phase phase() {
        long handle = enter();
        try {
            return phaseValue(handle);
        } finally {
            leave();
        }
    }

    @Override
    public Statistics statistics() {
        long handle = enter();
        try {
            return statisticsValue(handle);
        } finally {
            leave();
        }
    }

    @Override
    public Optional<MissionValue> result(long invocation) {
        requireNonnegative(invocation);
        long handle = enter();
        try {
            return resultValue(handle, invocation);
        } finally {
            leave();
        }
    }

    private static void requireNonnegative(long value) {
        if (value < 0)
            throw new IllegalArgumentException("Negative action invocation or work");
    }

    @Override
    protected void destroy(long handle) { destroyValue(handle); }

    private static native Poll nextValue(long handle, long work);
    private static native MissionStatus changeValue(long handle, int operation, Receipt receipt,
                                                    long work);
    private static native Phase phaseValue(long handle);
    private static native Statistics statisticsValue(long handle);
    private static native Optional<MissionValue> resultValue(long handle, long invocation);
    private static native void destroyValue(long handle);
}
