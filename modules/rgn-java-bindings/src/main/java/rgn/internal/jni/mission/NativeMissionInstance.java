// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.mission;

import java.lang.annotation.Native;
import java.util.Objects;
import rgn.internal.jni.support.NativeOwner;
import rgn.mission.MissionAction.Phase;
import rgn.mission.MissionAction.Poll;
import rgn.mission.MissionAction.Receipt;
import rgn.mission.MissionEvent;
import rgn.mission.MissionFact;
import rgn.mission.MissionInstance;
import rgn.mission.MissionStatus;

public final class NativeMissionInstance extends NativeOwner implements MissionInstance {
    @Native private static final int RECEIVE = 0, CANCEL = 1, RESUME = 2;

    private NativeMissionInstance(long handle) { super(handle); }

    @Override
    public Snapshot snapshot() {
        long handle = enter();
        try {
            return snapshotValue(handle);
        } finally {
            leave();
        }
    }

    @Override
    public PostStatus post(MissionEvent event, long work) {
        Objects.requireNonNull(event);
        requireWork(work);
        long handle = enter();
        try {
            return postValue(handle, event, work);
        } finally {
            leave();
        }
    }

    @Override
    public MissionFact.Reading fact(MissionFact.Id id, long work) {
        Objects.requireNonNull(id);
        requireWork(work);
        long handle = enter();
        try {
            return factValue(handle, id.value(), work);
        } finally {
            leave();
        }
    }

    @Override
    public MissionStatus setFact(MissionFact.Write write, long work) {
        Objects.requireNonNull(write);
        requireWork(work);
        long handle = enter();
        try {
            return setFactValue(handle, write, work);
        } finally {
            leave();
        }
    }

    @Override
    public Step advance(long timeNanos, Observation observation, long work) {
        Objects.requireNonNull(observation);
        requireWork(work);
        long handle = enter();
        try {
            return advanceValue(handle, timeNanos, observation, work);
        } finally {
            leave();
        }
    }

    @Override
    public Poll nextAction(long work) {
        requireWork(work);
        long handle = enter();
        try {
            return nextActionValue(handle, work);
        } finally {
            leave();
        }
    }

    @Override
    public Phase actionPhase() {
        long handle = enter();
        try {
            return actionPhaseValue(handle);
        } finally {
            leave();
        }
    }

    private MissionStatus changeAction(int operation, Receipt receipt, long work) {
        requireWork(work);
        long handle = enter();
        try {
            return changeActionValue(handle, operation, receipt, work);
        } finally {
            leave();
        }
    }

    @Override public MissionStatus receiveAction(Receipt receipt, long work) {
        return changeAction(RECEIVE, Objects.requireNonNull(receipt), work);
    }
    @Override public MissionStatus cancelAction(long work) { return changeAction(CANCEL, null, work); }
    @Override public MissionStatus resumeAction(long work) { return changeAction(RESUME, null, work); }

    private static void requireWork(long work) {
        if (work < 0)
            throw new IllegalArgumentException("Negative mission work");
    }

    @Override
    protected void destroy(long handle) { destroyValue(handle); }

    private static native Snapshot snapshotValue(long handle);
    private static native PostStatus postValue(long handle, MissionEvent event, long work);
    private static native MissionFact.Reading factValue(long handle, long id, long work);
    private static native MissionStatus setFactValue(long handle, MissionFact.Write write, long work);
    private static native Step advanceValue(long handle, long timeNanos, Observation observation,
                                           long work);
    private static native Poll nextActionValue(long handle, long work);
    private static native Phase actionPhaseValue(long handle);
    private static native MissionStatus changeActionValue(long handle, int operation,
                                                          Receipt receipt, long work);
    private static native void destroyValue(long handle);
}
