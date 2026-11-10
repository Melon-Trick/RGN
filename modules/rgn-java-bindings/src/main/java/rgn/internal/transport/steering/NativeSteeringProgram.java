// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.steering;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.ArrayList;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringProgramInfo;
import rgn.internal.ffm.RgnSteeringProgramInput;
import rgn.internal.ffm.RgnSteeringProgramReport;
import rgn.internal.transport.NativeStatus;
import rgn.motion.steering.Steering.Input;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.SpringSettings;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRecipe;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.support.Status;

/** Creating-thread owner. All selection, validation and binding remain native. */
public final class NativeSteeringProgram implements SteeringProgram {
    private final Thread owner = Thread.currentThread();
    private final Snapshot snapshot;
    private final Report report;
    private MemorySegment handle;
    private boolean borrowed;

    private NativeSteeringProgram(MemorySegment handle, Snapshot snapshot, Report report) {
        this.handle = handle;
        this.snapshot = snapshot;
        this.report = report;
    }
    @Override
    public Snapshot snapshot() {
        return snapshot;
    }
    @Override
    public Report report() {
        return report;
    }
    @Override
    public Evaluation compose(Input input, ObservationSource source) {
        return compose(input, source, null);
    }
    @Override
    public Evaluation compose(Input input, ObservationSource source, SpringSettings spring) {
        try (var access = borrow(this)) {
            return SteeringProgramWire.compose(access.handle(), snapshot, input, source, spring);
        } catch (ExecutionException refused) {
            if (refused.status() != Status.REENTRANT)
                throw refused;
            return SteeringProgramWire.refusal(Status.REENTRANT, Issue.NONE, 0);
        }
    }
    private void requireOwner() {
        if (Thread.currentThread() != owner)
            throw new IllegalStateException("Steering program belongs to another thread");
    }
    private void requireOpen() {
        requireOwner();
        if (handle.equals(MemorySegment.NULL))
            throw new IllegalStateException("Steering program is closed");
    }
    @Override
    public void close() {
        requireOwner();
        if (handle.equals(MemorySegment.NULL))
            return;
        if (borrowed)
            throw new ExecutionException(Status.REENTRANT, null);
        var status = NativeStatus.decode(RgnNative.rgnSteeringProgramDestroy(handle));
        if (status != Status.READY)
            throw new ExecutionException(status, null);
        handle = MemorySegment.NULL;
    }
    /** Fixed native handle, shared immutable payload/snapshot, no reconstruction. */
    @Override
    public SteeringProgram share(long maximumWireBytes) {
        if (maximumWireBytes < 0)
            throw new IllegalArgumentException("Negative wire limit");
        try (var access = borrow(this); var call = Arena.ofConfined()) {
            var wire = new SteeringWire(call, maximumWireBytes, 0);
            var output = wire.allocate(ValueLayout.ADDRESS);
            var status =
                NativeStatus.decode(RgnNative.rgnSteeringProgramShare(access.handle(), output));
            if (status != Status.READY)
                throw new ExecutionException(status, null);
            var shared = output.get(ValueLayout.ADDRESS, 0);
            try {
                return new NativeSteeringProgram(shared, snapshot, report);
            } catch (RuntimeException | Error failure) {
                RgnNative.rgnSteeringProgramDestroy(shared);
                throw failure;
            }
        } catch (SteeringWire.Failure failure) {
            throw new ExecutionException(failure.status, null);
        }
    }
    /** O(1) scoped pin; no new C owner or payload. Holds across synchronous upcalls. */
    public static Borrow borrow(SteeringProgram program) {
        if (!(program instanceof NativeSteeringProgram nativeProgram))
            throw new IllegalArgumentException("An RGN-built steering program is required");
        return new Borrow(nativeProgram);
    }
    public static final class Borrow implements AutoCloseable {
        private NativeSteeringProgram program;
        private Borrow(NativeSteeringProgram program) {
            program.requireOpen();
            if (program.borrowed)
                throw new ExecutionException(Status.REENTRANT, null);
            this.program = program;
            program.borrowed = true;
        }
        public MemorySegment handle() {
            if (program == null)
                throw new IllegalStateException("Steering program borrow has ended");
            program.requireOwner();
            return program.handle;
        }
        @Override
        public void close() {
            if (program == null)
                return;
            program.requireOwner();
            program.borrowed = false;
            program = null;
        }
    }

    /** Shared recipe captures are private to setup. O(C) retained fixed handles and
     * Java entries for C choices; inherited payload/VM overhead are reported separately.
     * One setup credit per capture and per encoded guard node precedes the native grant.
     */
    public static final class Setup implements AutoCloseable {
        private record Entry(SteeringGuard guard, NativeSteeringRecipe recipe) {}
        private final Limits limits;
        private final Thread owner = Thread.currentThread();
        private final ArrayList<Entry> entries = new ArrayList<>();
        private long nodes, usedWork, captureWireBytes, capturedHandleBytes;
        private Status status = Status.READY;
        private Issue issue = Issue.NONE;
        private boolean fallback, sealed;
        public Setup(Limits limits) {
            this.limits = Objects.requireNonNull(limits);
        }
        private void requireOwner() {
            if (Thread.currentThread() != owner)
                throw new IllegalStateException(
                    "Steering program builder belongs to another thread");
        }
        private void requireSetup() {
            requireOwner();
            if (sealed)
                throw new IllegalStateException("Steering program builder is closed");
        }
        private void fail(Status status, Issue issue) {
            if (this.status == Status.READY) {
                this.status = status;
                this.issue = issue;
            }
        }
        private boolean consume(long work) {
            if (work > limits.work() - usedWork) {
                fail(Status.WORK_LIMIT, Issue.NONE);
                return false;
            }
            usedWork += work;
            return true;
        }
        public void when(SteeringGuard guard, SteeringRecipe recipe) {
            requireSetup();
            Objects.requireNonNull(guard);
            append(guard, recipe);
        }
        public void otherwise(SteeringRecipe recipe) {
            requireSetup();
            append(null, recipe);
        }
        private void append(SteeringGuard guard, SteeringRecipe recipe) {
            Objects.requireNonNull(recipe);
            if (fallback)
                throw new IllegalStateException("Fallback already captured");
            if (status != Status.READY)
                return;
            if (entries.size() >= limits.maximumChoices() ||
                (guard != null && (entries.size() >= limits.guards().maximumConditions() ||
                                   guard.nodes() > limits.guards().maximumNodes() - nodes))) {
                fail(Status.MEMORY_LIMIT, Issue.TERM_LIMIT);
                return;
            }
            if (guard != null && guard.depth() > limits.guards().maximumDepth()) {
                fail(Status.MEMORY_LIMIT, Issue.TERM_LIMIT);
                return;
            }
            if (!consume(1))
                return;
            NativeSteeringRecipe captured;
            try {
                captured = NativeSteeringRecipe.share(recipe,
                                                      limits.maximumWireBytes() - captureWireBytes);
            } catch (SteeringWire.Failure failure) {
                fail(failure.status, failure.issue);
                return;
            } catch (ExecutionException failure) {
                fail(failure.status(), Issue.NONE);
                return;
            }
            try {
                entries.add(new Entry(guard, captured));
            } catch (RuntimeException | Error failure) {
                captured.close();
                throw failure;
            }
            captureWireBytes += ValueLayout.ADDRESS.byteSize();
            capturedHandleBytes =
                Math.addExact(capturedHandleBytes, captured.report().handleBytes());
            if (guard == null)
                fallback = true;
            else
                nodes += guard.nodes();
        }
        private Report refusal(long wire) {
            return new Report(status, issue, usedWork, 0, 0, 0, 0, 0, 0, 0, captureWireBytes + wire,
                              capturedHandleBytes);
        }
        public Build build() {
            requireSetup();
            sealed = true;
            if (!fallback)
                fail(Status.INVALID, Issue.INVALID_INPUT);
            if (status != Status.READY)
                return new Build(refusal(0), Optional.empty());
            long encodingWork = limits.work() - usedWork;
            if (!consume(nodes))
                return new Build(refusal(0), Optional.empty());
            var branches = new ArrayList<Branch>(entries.size() - 1);
            for (int i = 0; i + 1 < entries.size(); ++i)
                branches.add(new Branch(entries.get(i).guard(), entries.get(i).recipe().axes()));
            var snapshot = new Snapshot(branches, entries.getLast().recipe().axes(), nodes);
            Build result;
            try (var call = Arena.ofConfined()) {
                var wire = new SteeringWire(call, limits.maximumWireBytes() - captureWireBytes, 0);
                try {
                    result = create(wire, snapshot, encodingWork);
                } catch (SteeringWire.Failure failure) {
                    fail(failure.status, failure.issue);
                    return new Build(refusal(wire.used()), Optional.empty());
                }
            }
            // Native publication succeeded before captures retire. Failed/reentrant setup
            // keeps them owned until explicit close outside the enclosing callback.
            if (result.program().isPresent()) {
                try {
                    release();
                } catch (RuntimeException | Error failure) {
                    result.program().orElseThrow().close();
                    throw failure;
                }
            }
            return result;
        }
        private Build create(SteeringWire wire, Snapshot snapshot, long encodingWork) {
            var input = RgnSteeringProgramInput.allocate(wire);
            var report = RgnSteeringProgramReport.allocate(wire);
            var output = wire.allocate(ValueLayout.ADDRESS);
            var info = RgnSteeringProgramInfo.allocate(wire);
            var choices = wire.allocate(ValueLayout.ADDRESS, entries.size());
            var roots = entries.subList(0, entries.size() - 1);
            RgnSteeringProgramInput.nodes(
                input, wire.guardNodes(roots, Entry::guard, nodes, encodingWork));
            RgnSteeringProgramInput.choices(input, choices);
            RgnSteeringProgramInput.nodeCount(input, nodes);
            RgnSteeringProgramInput.choiceCount(input, entries.size());
            RgnSteeringProgramInput.maximumConditions(input, limits.guards().maximumConditions());
            RgnSteeringProgramInput.maximumNodes(input, limits.guards().maximumNodes());
            RgnSteeringProgramInput.maximumDepth(input, limits.guards().maximumDepth());
            RgnSteeringProgramInput.maximumGuardBytes(input, limits.maximumGuardBytes());
            RgnSteeringProgramInput.maximumChoices(input, limits.maximumChoices());
            RgnSteeringProgramInput.maximumBytes(input, limits.maximumBytes());
            RgnSteeringProgramInput.maximumConversionBytes(input, limits.maximumConversionBytes());
            RgnSteeringProgramInput.work(input, limits.work() - usedWork);
            var pins = new NativeSteeringRecipe.Borrow[entries.size()];
            Status result;
            try {
                for (int index = 0; index < entries.size(); ++index) {
                    pins[index] = NativeSteeringRecipe.borrow(entries.get(index).recipe());
                    choices.setAtIndex(ValueLayout.ADDRESS, index, pins[index].handle());
                }
                result =
                    NativeStatus.decode(RgnNative.rgnSteeringProgramCreate(input, output, report));
            } finally {
                for (var pin : pins)
                    if (pin != null)
                        pin.close();
            }
            var handle = output.get(ValueLayout.ADDRESS, 0);
            try {
                usedWork += RgnSteeringProgramReport.work(report);
                var builtReport =
                    new Report(result, SteeringWire.issue(RgnSteeringProgramReport.issue(report)),
                               usedWork, RgnSteeringProgramReport.guardResidentBytes(report),
                               RgnSteeringProgramReport.guardPeakBytes(report),
                               RgnSteeringProgramReport.programResidentBytes(report),
                               RgnSteeringProgramReport.programPeakBytes(report),
                               RgnSteeringProgramReport.conversionPeakBytes(report),
                               RgnSteeringProgramReport.quotaControlBytes(report),
                               RgnSteeringProgramReport.handleBytes(report),
                               captureWireBytes + wire.used(), capturedHandleBytes);
                if (result != Status.READY)
                    return new Build(builtReport, Optional.empty());
                var inspected =
                    NativeStatus.decode(RgnNative.rgnSteeringProgramInspect(handle, info));
                if (inspected != Status.READY)
                    throw new ExecutionException(inspected, null);
                if (RgnSteeringProgramInfo.choices(info) != snapshot.choices() ||
                    RgnSteeringProgramInfo.conditions(info) != snapshot.branches().size() ||
                    RgnSteeringProgramInfo.nodes(info) != nodes)
                    throw new LinkageError("Invalid native program inspection");
                return new Build(builtReport, Optional.of(new NativeSteeringProgram(
                                                  handle, snapshot, builtReport)));
            } catch (RuntimeException | Error failure) {
                if (result == Status.READY) {
                    var cleanup = NativeStatus.decode(RgnNative.rgnSteeringProgramDestroy(handle));
                    if (cleanup != Status.READY)
                        failure.addSuppressed(new ExecutionException(cleanup, null));
                }
                throw failure;
            }
        }
        private void release() {
            while (!entries.isEmpty()) {
                entries.getLast().recipe().close();
                entries.removeLast();
            }
        }
        @Override
        public void close() {
            requireOwner();
            sealed = true;
            release();
        }
    }
}
