// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.Optional;
import rgn.GroundExecution.Observation;
import rgn.GroundExecution.Proposal;
import rgn.GroundExecution.Receipt;
import rgn.GroundExecution.SampleResult;
import rgn.GroundHost.Validator;
import rgn.GroundPlanner.Phase;
import rgn.GroundPlanner.Plan;
import rgn.GroundPlanner.PlanningException;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Revision;
import rgn.internal.ffm.RgnGroundHost;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnRepairReport;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSessionAdmissionReport;
import rgn.internal.ffm.RgnSessionReport;

import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** Owner-thread Ground repair on a fixed canonical source, with the session's observed authority. */
public final class GroundSession implements AutoCloseable {
    /** The Ground search strategy field is superseded by this session's LPA* strategy. */
    public record Input(GroundRequest ground, Revision source, Revision graph,
                        long searchScratchBytes, long changedStates) {
        public Input {
            if (searchScratchBytes < 0 || changedStates < 0) {
                throw new IllegalArgumentException("Session limits must be nonnegative");
            }
        }
    }

    public record Change(Revision source, Revision fromGraph, Revision toGraph, Revision request,
                         Revision world, long work, long inputBytes) {
        public Change {
            if (work < 0 || inputBytes < 0) {
                throw new IllegalArgumentException("Repair limits must be nonnegative");
            }
        }
    }

    public record Report(GroundPlanner.Report plan, Revision source, Revision graph, Revision request,
                         Revision snapshotWorld, Revision liveWorld, long episode, long totalSearchWork) {}

    public enum Disposition {
        ACCEPTED(RgnNative.rgnRepairAccepted()),
        BUSY(RgnNative.rgnRepairBusy()),
        TERMINAL(RgnNative.rgnRepairTerminal()),
        INVALID(RgnNative.rgnRepairInvalid()),
        RESTART_REQUIRED(RgnNative.rgnRepairRestartRequired()),
        REFUSED(RgnNative.rgnRepairRefused());

        private static final Disposition[] VALUES = values();
        private final int wire;

        Disposition(int wire) {
            this.wire = wire;
        }

        static Disposition fromWire(int wire) {
            for (var disposition : VALUES) {
                if (disposition.wire == wire) {
                    return disposition;
                }
            }
            throw new LinkageError("Unknown RGN repair disposition " + wire);
        }
    }

    public record Repair(Status status, Disposition disposition, boolean committed, long work,
                         Report session, Optional<Throwable> callbackFailure) {}

    public record Admission(Status status, boolean committed, Optional<GroundExecution.Report> execution,
                            Optional<Throwable> callbackFailure) {}

    private final Plan plan;
    private final GroundExecution execution;
    private final MemorySegment reportBuffer;
    private final long changedStates;
    private Arena snapshot;

    private GroundSession(Plan plan, Arena snapshot, long changedStates) {
        this.plan = plan;
        this.snapshot = snapshot;
        this.changedStates = changedStates;
        execution = new GroundExecution(plan, plan.handle(), plan.lifetime());
        reportBuffer = RgnSessionReport.allocate(plan.lifetime());
    }

    static GroundSession open(Input input, GroundHost initial, Validator live) {
        Objects.requireNonNull(initial);
        Objects.requireNonNull(live);
        var geometry = GroundWire.geometry(input.ground());
        var snapshot = Arena.ofConfined();
        Plan owner = null;
        boolean transferred = false;
        try {
            owner = GroundPlanner.openNative(true, (call, lifetime, callbacks, handle, report) -> {
                var snapshotHost = callbacks.groundHost(call, initial::validate, snapshot);
                RgnGroundHost.sample(snapshotHost, callbacks.sampler(initial, call));
                var liveHost = callbacks.groundHost(call, live, lifetime);
                var output = RgnSessionReport.allocate(call);
                int status = RgnNative.rgnGroundSession(GroundSessionWire.input(call, input),
                    geometry.triangles(call), geometry.triangleCount(), geometry.moves(call),
                    geometry.moveCount(), snapshotHost, liveHost, handle, output);
                report.copyFrom(RgnSessionReport.plan(output));
                return status;
            });
            var result = new GroundSession(owner, snapshot, input.changedStates());
            transferred = true;
            return result;
        } finally {
            if (!transferred) {
                if (owner != null) {
                    owner.close();
                }
                snapshot.close();
            }
        }
    }

    public Report report() {
        plan.requireOpen();
        var status = Status.fromWire(RgnNative.rgnSessionReport(plan.handle(), reportBuffer));
        checkAccess(status);
        var report = GroundSessionWire.report(reportBuffer);
        if (status != report.plan().status()) {
            throw new LinkageError("RGN session report did not match its status " + status);
        }
        return report;
    }

    public Report advance(long maximumSteps) {
        plan.advance(maximumSteps);
        return report();
    }

    public Optional<Phase> phase(long index) {
        return plan.phase(index);
    }

    /** Publish the revision already observed by the live validator. */
    public Status publishWorld(Revision world) {
        plan.enterNative();
        try (var call = Arena.ofConfined()) {
            var revision = RgnRevision.allocate(call);
            GroundWire.write(revision, world);
            return Status.fromWire(RgnNative.rgnGroundSessionPublishWorld(plan.handle(), revision));
        } finally {
            plan.leaveNative();
        }
    }

    /** Borrow the complete list of affected canonical IDs for this call. */
    public Repair repair(Change change, long[] ids, Validator validator) {
        plan.requireOpen();
        Objects.requireNonNull(validator);
        if (ids.length > changedStates || ids.length > change.inputBytes() / JAVA_LONG.byteSize()) {
            return new Repair(Status.MEMORY_LIMIT, Disposition.REFUSED, false, 0, report(),
                Optional.empty());
        }
        plan.enterNative();
        Arena staged = null;
        try (var call = Arena.ofConfined()) {
            staged = Arena.ofConfined();
            var host = plan.callbacks().groundHost(call, validator, staged);
            var output = RgnRepairReport.allocate(call);
            // Copy N IDs in O(N) time and temporary transfer bytes. The Java
            // buffer and native conversion are bounded separately by inputBytes.
            var changed = ids.length == 0 ? MemorySegment.NULL : call.allocateFrom(JAVA_LONG, ids);
            int code = RgnNative.rgnGroundSessionRepair(plan.handle(), GroundSessionWire.change(call, change),
                changed, ids.length, host, output);
            boolean committed = RgnRepairReport.committed(output) != 0;
            if (committed) {
                var retired = snapshot;
                snapshot = staged;
                staged = null;
                retired.close();
            }
            var status = Status.fromWire(code);
            checkAccess(status);
            return new Repair(status, Disposition.fromWire(RgnRepairReport.disposition(output)),
                committed, RgnRepairReport.updateWork(output),
                GroundSessionWire.report(RgnRepairReport.session(output)),
                Optional.ofNullable(plan.callbackFailure()));
        } finally {
            try {
                if (staged != null) {
                    staged.close();
                }
            } finally {
                plan.leaveNative();
            }
        }
    }

    public Admission admit(Revision identity, long maximumWork) {
        if (maximumWork < 0) {
            throw new IllegalArgumentException("Negative execution work grant");
        }
        plan.enterNative();
        try (var call = Arena.ofConfined()) {
            var revision = RgnRevision.allocate(call);
            GroundWire.write(revision, identity);
            var output = RgnSessionAdmissionReport.allocate(call);
            var status = Status.fromWire(RgnNative.rgnSessionAdmit(plan.handle(), revision, maximumWork, output));
            var report = RgnSessionAdmissionReport.hasExecution(output) != 0
                ? Optional.of(execution.readAdmission(RgnSessionAdmissionReport.execution(output)))
                : Optional.<GroundExecution.Report>empty();
            return new Admission(status, RgnSessionAdmissionReport.committed(output) != 0, report,
                Optional.ofNullable(plan.callbackFailure()));
        } finally {
            plan.leaveNative();
        }
    }

    public Proposal propose(Observation observation, double step) {
        return execution.propose(observation, step);
    }

    public GroundExecution.Report acknowledge(Receipt receipt) {
        return execution.acknowledge(receipt);
    }

    public GroundExecution.Report requestInterruption() {
        return execution.requestInterruption();
    }

    public SampleResult samplePending(long sequence, Revision currentSource, long maximumWork) {
        return execution.samplePending(sequence, currentSource, maximumWork);
    }

    private static void checkAccess(Status status) {
        if (status == Status.REENTRANT || status == Status.WRONG_THREAD) {
            throw new PlanningException(new GroundPlanner.Report(status, 0, 0, 0, 0), null);
        }
    }

    @Override
    public void close() {
        plan.close();
        if (snapshot.scope().isAlive()) {
            snapshot.close();
        }
    }
}
