// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.smoothing;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSmoothingCurveConstraints;
import rgn.internal.ffm.RgnSmoothingKnot;
import rgn.internal.ffm.RgnSmoothingPassInfo;
import rgn.internal.ffm.RgnSmoothingPhase;
import rgn.internal.ffm.RgnSmoothingTrial;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.motion.smoothing.SmoothingPass;
import rgn.support.Status;

/** Borrow implementation; no public native-token constructor. */
final class SmoothingPassHandle implements SmoothingPass {
    private final long token;
    private final Thread owner = Thread.currentThread();
    private final Arena arena;
    private final MemorySegment info;
    private final MemorySegment phase;
    private final MemorySegment trial;

    SmoothingPassHandle(long token, Arena arena) {
        this.token = token;
        this.arena = arena;
        info = RgnSmoothingPassInfo.allocate(arena);
        phase = RgnSmoothingPhase.allocate(arena);
        trial = RgnSmoothingTrial.allocate(arena);
    }

    private boolean active() {
        return Thread.currentThread() == owner && arena.scope().isAlive();
    }

    @Override
    public Info inspect() {
        if (!active()) {
            return new Info(Status.STALE, 0, 0, 0, 0, 0, 0, false);
        }
        var status = NativeStatus.decode(RgnNative.rgnSmoothingPassRead(token, info));
        return new Info(status, RgnSmoothingPassInfo.phases(info),
            RgnSmoothingPassInfo.position(info), RgnSmoothingPassInfo.windowEnd(info),
            RgnSmoothingPassInfo.attemptsRemaining(info), RgnSmoothingPassInfo.availableWork(info),
            RgnSmoothingPassInfo.maximumScratchBytes(info),
            RgnSmoothingPassInfo.allowReshape(info) != 0);
    }

    @Override
    public PhaseResult phase(long index) {
        if (!active()) {
            return new PhaseResult(Status.STALE, Optional.empty());
        }
        var status = NativeStatus.decode(RgnNative.rgnSmoothingPassPhase(token, index, phase));
        var value = status == Status.READY
            ? Optional.of(new TimedPhase(MovementWire.phase(RgnSmoothingPhase.phase(phase)),
                  RgnSmoothingPhase.begin(phase), RgnSmoothingPhase.end(phase)))
            : Optional.<TimedPhase>empty();
        return new PhaseResult(status, value);
    }

    @Override
    public Status keep() {
        return active() ? NativeStatus.decode(RgnNative.rgnSmoothingPassKeep(token)) : Status.STALE;
    }

    /** Try replacing the run from the cursor to the exclusive end. */
    @Override
    public Trial shortcut(long end) {
        if (!active()) {
            return new Trial(Status.STALE, false);
        }
        var status = NativeStatus.decode(RgnNative.rgnSmoothingPassShortcut(token, end, trial));
        return new Trial(status, RgnSmoothingTrial.accepted(trial) != 0);
    }

    /** The knots replace consecutive internal boundaries beginning after the cursor. */
    @Override
    public Trial reshape(List<Knot> knots) {
        return reshapeTrial(knots, null);
    }
    /** Same transaction, with checks on the exact realized cubic reference. */
    @Override
    public Trial reshape(List<Knot> knots, CurveConstraints constraints) {
        return reshapeTrial(knots, Objects.requireNonNull(constraints));
    }
    private Trial reshapeTrial(List<Knot> knots, CurveConstraints constraints) {
        var view = inspect();
        if (view.status() != Status.READY) {
            return new Trial(view.status(), false);
        }
        if (!view.allowReshape()) {
            return new Trial(Status.UNSUPPORTED, false);
        }
        int count = knots.size();
        if (count == 0 || count >= view.windowEnd() - view.position()) {
            return new Trial(Status.INVALID, false);
        }
        long constraintBytes = constraints == null ? 0 : RgnSmoothingCurveConstraints.sizeof();
        if (view.maximumScratchBytes() < constraintBytes
            || count > (view.maximumScratchBytes() - constraintBytes) / RgnSmoothingKnot.sizeof()) {
            return new Trial(Status.MEMORY_LIMIT, false);
        }
        // N knots occupy O(N) transfer bytes and time. Each transfer lives
        // only through its trial, and native conversion has a separate cap.
        try (var transfer = Arena.ofConfined()) {
            var wire = RgnSmoothingKnot.allocateArray(count, transfer);
            int index = 0;
            for (var knot : knots) {
                var entry = RgnSmoothingKnot.asSlice(wire, index++);
                GeometryWire.write(RgnSmoothingKnot.position(entry), knot.position());
                GeometryWire.write(RgnSmoothingKnot.velocity(entry), knot.velocity());
                RgnSmoothingKnot.time(entry, knot.time());
            }
            if (index != count) {
                throw new IllegalArgumentException("Knot list changed during smoothing");
            }
            Status status;
            if (constraints == null) {
                status = NativeStatus.decode(
                    RgnNative.rgnSmoothingPassReshape(token, wire, count, trial));
            } else {
                var checks = RgnSmoothingCurveConstraints.allocate(transfer);
                RgnSmoothingCurveConstraints.maximumAccelerationError(
                    checks, constraints.maximumAccelerationError());
                RgnSmoothingCurveConstraints.zeroBoundaryAcceleration(
                    checks, constraints.zeroBoundaryAcceleration() ? 1 : 0);
                status = NativeStatus.decode(RgnNative.rgnSmoothingPassReshapeConstrained(
                    token, wire, count, checks, trial));
            }
            return new Trial(status, RgnSmoothingTrial.accepted(trial) != 0);
        }
    }
}
