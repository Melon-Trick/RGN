// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.steering;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import rgn.internal.ffm.RgnAcquireSteeringObservation;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringExtendedComposition;
import rgn.internal.ffm.RgnSteeringProgramObservations;
import rgn.internal.ffm.RgnSteeringSelectionReport;
import rgn.internal.transport.NativeStatus;
import rgn.motion.steering.Steering.ExtendedReport;
import rgn.motion.steering.Steering.Input;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.SpringSettings;
import rgn.motion.steering.SteeringProgram.Acquisition;
import rgn.motion.steering.SteeringProgram.Evaluation;
import rgn.motion.steering.SteeringProgram.ObservationSource;
import rgn.motion.steering.SteeringProgram.Snapshot;
import rgn.motion.steering.SteeringRecipe;
import rgn.support.Status;

/** Synchronous observation transport. No selection or native pointer escapes to user code. */
public final class SteeringProgramWire {
    private final SteeringWire wire;
    private final Snapshot snapshot;
    private final ObservationSource source;
    private Throwable failure;

    private SteeringProgramWire(SteeringWire wire, Snapshot snapshot, ObservationSource source) {
        this.wire = wire;
        this.snapshot = snapshot;
        this.source = source;
    }
    private static final class Scope implements Acquisition {
        private final Thread owner = Thread.currentThread();
        private final long branch, available;
        private final SteeringRecipe.Axes recipe;
        private long used;
        private boolean active = true, exhausted;
        private Scope(long branch, long available, SteeringRecipe.Axes recipe) {
            this.branch = branch;
            this.available = available;
            this.recipe = recipe;
        }
        private void requireActive() {
            if (Thread.currentThread() != owner || !active)
                throw new IllegalStateException(
                    "Steering acquisition scope has ended or belongs to another thread");
        }
        @Override
        public long branch() {
            requireActive();
            return branch;
        }
        @Override
        public SteeringRecipe.Axes recipe() {
            requireActive();
            return recipe;
        }
        @Override
        public long remainingWork() {
            requireActive();
            return exhausted ? 0 : available - used;
        }
        @Override
        public boolean consume(long credits) {
            requireActive();
            if (credits < 0 || exhausted || credits > available - used) {
                exhausted = true;
                return false;
            }
            used += credits;
            return true;
        }
        // UINT64_MAX exceeds the incoming signed Java grant, even when the source
        // ignores consume(false). Native WorkBudget latches exhaustion itself.
        private long spent() {
            return exhausted ? -1L : used;
        }
    }

    private int acquire(MemorySegment user, long branch, long remaining, MemorySegment spent,
                        MemorySegment issue, MemorySegment output) {
        try {
            // Establish fixed output views before host work. No view allocation is
            // needed to record its debit in finally, including a host allocation failure.
            return acquireScoped(branch, remaining,
                                 spent.reinterpret(ValueLayout.JAVA_LONG.byteSize()),
                                 issue.reinterpret(ValueLayout.JAVA_INT.byteSize()),
                                 output.reinterpret(RgnSteeringExtendedComposition.sizeof()));
        } catch (Throwable thrown) {
            // Includes failures establishing/finalizing the views, not only user code.
            // C initializes spent/issue/output before calling us. Never unwind an upcall.
            failure = thrown;
            return NativeStatus.encode(thrown instanceof OutOfMemoryError
                                           ? Status.ALLOCATION_FAILURE
                                           : Status.CALLBACK_FAILURE);
        }
    }

    private int acquireScoped(long branch, long remaining, MemorySegment spent, MemorySegment issue,
                              MemorySegment output) {
        Scope scope = null;
        try {
            scope = new Scope(branch, remaining, snapshot.choice(branch));
            var acquired = Objects.requireNonNull(source.acquire(scope),
                                                  "Missing steering observation result");
            issue.set(ValueLayout.JAVA_INT, 0, SteeringWire.issue(acquired.issue()));
            if (acquired.status() == Status.READY) {
                if (acquired.composition() == null) {
                    issue.set(ValueLayout.JAVA_INT, 0, SteeringWire.issue(Issue.INVALID_INPUT));
                    return NativeStatus.encode(Status.INVALID);
                }
                // O(selected payload) wire/time; inactive branches are never encoded.
                // Buffers belong to the outer wire arena, not to this callback scope.
                wire.writeExtendedComposition(output, acquired.composition());
            }
            return NativeStatus.encode(acquired.status());
        } catch (SteeringWire.Failure refused) {
            issue.set(ValueLayout.JAVA_INT, 0, SteeringWire.issue(refused.issue));
            return NativeStatus.encode(refused.status);
        } catch (Throwable thrown) {
            failure = thrown;
            issue.set(ValueLayout.JAVA_INT, 0, SteeringWire.issue(Issue.NONE));
            return NativeStatus.encode(thrown instanceof OutOfMemoryError
                                           ? Status.ALLOCATION_FAILURE
                                           : Status.CALLBACK_FAILURE);
        } finally {
            if (scope != null)
                scope.active = false;
            spent.set(ValueLayout.JAVA_LONG, 0, scope == null ? 0 : scope.spent());
        }
    }

    public static Evaluation compose(MemorySegment program, Snapshot snapshot, Input input,
                                     ObservationSource source, SpringSettings spring) {
        Objects.requireNonNull(source);
        return SteeringWire.withWire(
            input,
            (wire, request)
                -> {
                try (var callbacks = Arena.ofConfined()) {
                    var acquisition = new SteeringProgramWire(wire, snapshot, source);
                    var observations = RgnSteeringProgramObservations.allocate(wire);
                    RgnSteeringProgramObservations.choiceCount(observations, snapshot.choices());
                    RgnSteeringProgramObservations.acquire(
                        observations,
                        RgnAcquireSteeringObservation.allocate(acquisition::acquire, callbacks));
                    var output = RgnSteeringSelectionReport.allocate(wire);
                    var status = NativeStatus.decode(RgnNative.rgnSteeringProgramCompose(
                        program, request, observations,
                        spring == null ? MemorySegment.NULL : wire.springSettings(spring), output));
                    return new Evaluation(
                        SteeringWire.readExtended(
                            status, RgnSteeringSelectionReport.selected(output), wire.used()),
                        RgnSteeringSelectionReport.hasBranch(output) == 0
                            ? OptionalLong.empty()
                            : OptionalLong.of(RgnSteeringSelectionReport.branch(output)),
                        Optional.ofNullable(acquisition.failure));
                }
            },
            refused
            -> new Evaluation(new ExtendedReport(refused, false, OptionalDouble.empty()),
                              OptionalLong.empty(), Optional.empty()),
            true);
    }
    public static Evaluation refusal(Status status, Issue issue, long wireBytes) {
        return new Evaluation(new ExtendedReport(SteeringWire.refusal(status, issue, wireBytes),
                                                 false, OptionalDouble.empty()),
                              OptionalLong.empty(), Optional.empty());
    }
}
