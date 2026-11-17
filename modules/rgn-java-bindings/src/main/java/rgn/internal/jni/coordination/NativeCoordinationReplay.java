// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.coordination;

import java.util.List;
import java.util.Objects;
import rgn.coordination.CoordinationReplay;
import rgn.internal.jni.support.NativeOwner;
import rgn.movement.Observation;
import rgn.navigation.execution.MovementExecution;

final class NativeCoordinationReplay extends NativeOwner.View implements CoordinationReplay {
    NativeCoordinationReplay(NativeCoordinationSchedule owner) { super(owner); }

    @Override
    public long nextSlot() {
        long address = enter();
        try {
            return nextValue(address);
        } finally {
            leave();
        }
    }

    @Override
    public Report open(List<Member> members) {
        return openSlot(members, null);
    }

    @Override
    public Report open(List<Member> members, long[] progress) {
        return openSlot(members, Objects.requireNonNull(progress));
    }

    private Report openSlot(List<Member> members, long[] progress) {
        long address = enter();
        try {
            return openValue(address, members, progress);
        } finally {
            leave();
        }
    }

    @Override
    public Report approve(int member, MovementExecution execution, Observation fresh) {
        if (member < 0)
            throw new IllegalArgumentException("Negative member index");
        long address = enter();
        try {
            return approveValue(address, member, execution, fresh);
        } finally {
            leave();
        }
    }

    @Override
    public Report settle(List<MovementExecution> executions) {
        long address = enter();
        try {
            return settleValue(address, executions);
        } finally {
            leave();
        }
    }

    private static native Report openValue(long address, List<Member> members, long[] progress);
    private static native Report approveValue(long address, int member, MovementExecution execution,
                                              Observation fresh);
    private static native Report settleValue(long address, List<MovementExecution> executions);
    private static native long nextValue(long address);
}
