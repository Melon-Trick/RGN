// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.execution;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;
import rgn.coordination.PhaseCoordination.Permit;
import rgn.internal.ffm.RgnExecutionCommand;
import rgn.internal.ffm.RgnExecutionReceipt;
import rgn.internal.ffm.RgnExecutionReport;
import rgn.internal.ffm.RgnExecutionSamples;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnPhasePermitInput;
import rgn.internal.ffm.RgnPhasePermitPeer;
import rgn.internal.ffm.RgnReferenceSample;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.runtime.navigation.NativeExecution;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.movement.Observation;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Event;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.Reference;
import rgn.navigation.execution.MovementExecution.References;
import rgn.navigation.execution.MovementExecution.Report;
import rgn.navigation.execution.MovementExecution.SampleResult;
import rgn.support.Revision;
import rgn.support.Status;

public final class ExecutionWire {
    private static final Authority[] AUTHORITIES = Authority.values();
    private static final CommandKind[] KINDS = CommandKind.values();
    private static final Event[] EVENTS = Event.values();
    private static final Issue[] ISSUES = Issue.values();
    private static final Phase[] PHASES = Phase.values();

    private ExecutionWire() {}

    public static void write(MemorySegment output, Observation value) {
        MovementWire.write(output, value);
    }

    public static void write(MemorySegment output, Receipt value) {
        GeometryWire.write(RgnExecutionReceipt.execution(output), value.execution());
        RgnExecutionReceipt.sequence(output, value.sequence());
        RgnExecutionReceipt.disposition(output, DISPOSITION_CODES[value.disposition().ordinal()]);
        RgnExecutionReceipt.issue(output, ISSUE_CODES[value.issue().ordinal()]);
        RgnExecutionReceipt.movement(output, NativeStatus.encode(value.movement()));
        RgnExecutionReceipt.hasObservation(output, value.observation().isPresent() ? 1 : 0);
        if (value.observation().isPresent()) {
            write(RgnExecutionReceipt.observation(output), value.observation().get());
        }
        writeRevision(RgnExecutionReceipt.regionalRevision(output), value.regionalRevision());
        writeRevision(RgnExecutionReceipt.regionalContinuation(output),
                      value.regionalContinuation());
    }

    private static void writeRevision(MemorySegment output, Optional<Revision> revision) {
        output.fill((byte)0);
        revision.ifPresent(value -> GeometryWire.write(output, value));
    }

    public static Optional<Revision> readRevision(MemorySegment value) {
        return RgnRevision.identity(value) == 0 ? Optional.empty()
                                                : Optional.of(GeometryWire.revision(value));
    }

    public static Observation observation(MemorySegment value) {
        return MovementWire.observation(value);
    }

    public static Command command(MemorySegment value, Optional<Revision> coordination) {
        return command(value, coordination, Optional.empty());
    }

    public static Command command(MemorySegment value, Optional<Revision> coordination,
                                  Optional<Revision> boundary) {
        return new Command(
            GeometryWire.revision(RgnExecutionCommand.execution(value)),
            RgnExecutionCommand.sequence(value),
            decode(RgnExecutionCommand.kind(value), KINDS, KIND_CODES),
            observation(RgnExecutionCommand.before(value)),
            MovementWire.phase(RgnExecutionCommand.phase(value)), RgnExecutionCommand.begin(value),
            RgnExecutionCommand.end(value), RgnExecutionCommand.phaseFinal(value) != 0,
            RgnExecutionCommand.releasesAtPhaseEnd(value) != 0,
            readRevision(RgnExecutionCommand.regionalRevision(value)),
            readRevision(RgnExecutionCommand.regionalContinuation(value)), coordination, boundary);
    }

    public static Report report(MemorySegment value) {
        var arrival = RgnExecutionReport.hasArrival(value) == 0
                          ? Optional.<Observation>empty()
                          : Optional.of(observation(RgnExecutionReport.arrival(value)));
        return new Report(
            decode(RgnExecutionReport.event(value), EVENTS, EVENT_CODES),
            decode(RgnExecutionReport.phase(value), PHASES, PHASE_CODES),
            decode(RgnExecutionReport.authority(value), AUTHORITIES, AUTHORITY_CODES),
            decode(RgnExecutionReport.issue(value), ISSUES, ISSUE_CODES),
            NativeStatus.decode(RgnExecutionReport.movement(value)), RgnExecutionReport.work(value),
            RgnExecutionReport.movementIndex(value), RgnExecutionReport.pendingSequence(value),
            RgnExecutionReport.elapsed(value), RgnExecutionReport.movementElapsed(value),
            RgnExecutionReport.interruptionRequested(value) != 0, arrival,
            RecoveryWire.report(RgnExecutionReport.recovery(value)));
    }

    public static SampleResult samples(MemorySegment value, Status status) {
        var references =
            status == Status.READY
                ? Optional.of(new References(reference(RgnExecutionSamples.begin(value)),
                                             reference(RgnExecutionSamples.end(value))))
                : Optional.<References>empty();
        return new SampleResult(status, RgnExecutionSamples.work(value), references);
    }

    public static Reference reference(MemorySegment value) {
        return new Reference(GeometryWire.point(RgnReferenceSample.position(value)),
                             GeometryWire.point(RgnReferenceSample.velocity(value)),
                             GeometryWire.point(RgnReferenceSample.acceleration(value)),
                             RgnReferenceSample.hostState(value));
    }

    // For S closed values: O(S) decode time, O(1) temporary space and O(S)
    // retained catalogue arrays initialized once. Ordinals index Java entries
    // only; every native protocol code is an explicit C constant.
    private static final int[] PHASE_CODES = {
        RgnNative.rgnExecReady(),           RgnNative.rgnExecActive(),
        RgnNative.rgnExecAwaitingReceipt(), RgnNative.rgnExecNeedsInterruption(),
        RgnNative.rgnExecCompleted(),       RgnNative.rgnExecInterrupted(),
        RgnNative.rgnExecFailed()};
    private static final int[] AUTHORITY_CODES = {RgnNative.rgnAuthorityFree(),
                                                  RgnNative.rgnAuthorityOwned(),
                                                  RgnNative.rgnAuthorityUnknown()};
    private static final int[] KIND_CODES = {
        RgnNative.rgnCommandBegin(), RgnNative.rgnCommandAdvance(), RgnNative.rgnCommandInterrupt(),
        RgnNative.rgnCommandTransition(), RgnNative.rgnCommandRetarget()};
    private static final int[] DISPOSITION_CODES = {RgnNative.rgnReceiptApplied(),
                                                    RgnNative.rgnReceiptDeclined(),
                                                    RgnNative.rgnReceiptUnknown()};
    private static final int[] ISSUE_CODES = {RgnNative.rgnIssueNone(),
                                              RgnNative.rgnIssueInvalidSettings(),
                                              RgnNative.rgnIssueInvalidInput(),
                                              RgnNative.rgnIssueStaleObservation(),
                                              RgnNative.rgnIssueDeviation(),
                                              RgnNative.rgnIssueOwnership(),
                                              RgnNative.rgnIssueOutcomeUnknown(),
                                              RgnNative.rgnIssueInvalidReceipt(),
                                              RgnNative.rgnIssueMovementFailure(),
                                              RgnNative.rgnIssueDeclined()};
    private static final int[] EVENT_CODES = {RgnNative.rgnEventNone(),
                                              RgnNative.rgnEventCommandReady(),
                                              RgnNative.rgnEventAwaitingReceipt(),
                                              RgnNative.rgnEventBegan(),
                                              RgnNative.rgnEventAdvanced(),
                                              RgnNative.rgnEventCompleted(),
                                              RgnNative.rgnEventInterruptionRequested(),
                                              RgnNative.rgnEventInterrupted(),
                                              RgnNative.rgnEventDeclined(),
                                              RgnNative.rgnEventFailed(),
                                              RgnNative.rgnEventIgnored()};

    private static <T> T decode(int code, T[] values, int[] codes) {
        if (values.length != codes.length)
            throw new LinkageError("Incomplete RGN execution catalogue");
        for (int index = 0; index < values.length; ++index) {
            if (codes[index] == code)
                return values[index];
        }
        throw new LinkageError("Unknown RGN execution code " + code);
    }
    public static MemorySegment writePermit(Arena call, Permit permit) {
        int count = permit.peers().size();
        var limits = permit.limits();
        long bytes = RgnPhasePermitInput.sizeof() + RgnPhasePermitPeer.sizeof() * count;
        if (count == 0) {
            throw new ExecutionException(Status.INVALID, null);
        }
        if (bytes > limits.maximumWireBytes()) {
            throw new ExecutionException(Status.MEMORY_LIMIT, null);
        }
        if (count > limits.work()) {
            throw new ExecutionException(Status.WORK_LIMIT, null);
        }
        // For P peers the wire uses O(P) time and temporary bytes. Native
        // conversion and each execution's preparation have separate caps.
        var peers = RgnPhasePermitPeer.allocateArray(count, call);
        int index = 0;
        for (var peer : permit.peers()) {
            if (index == count || peer.actorIndex() < 0) {
                throw new ExecutionException(Status.INVALID, null);
            }
            var output = RgnPhasePermitPeer.asSlice(peers, index++);
            RgnPhasePermitPeer.owner(output, NativeExecution.planHandle(peer.owner()));
            GeometryWire.write(RgnPhasePermitPeer.execution(output), peer.execution());
            RgnPhasePermitPeer.actorIndex(output, peer.actorIndex());
            RgnPhasePermitPeer.body(output, peer.body());
            RgnPhasePermitPeer.observationVersion(output, peer.observationVersion());
            RgnPhasePermitPeer.receiptSequence(output, peer.receiptSequence());
            RgnPhasePermitPeer.trackingError(output, peer.trackingError());
        }
        if (index != count) {
            throw new ExecutionException(Status.INVALID, null);
        }
        var output = RgnPhasePermitInput.allocate(call);
        writePermitMetadata(output, permit);
        RgnPhasePermitInput.peers(output, peers);
        RgnPhasePermitInput.peerCount(output, count);
        RgnPhasePermitInput.work(output, limits.work());
        RgnPhasePermitInput.maximumBytes(output, limits.maximumBytes());
        return output;
    }

    public static void writePermitMetadata(MemorySegment output, Permit permit) {
        GeometryWire.write(RgnPhasePermitInput.revision(output), permit.revision());
        GeometryWire.write(RgnPhasePermitInput.population(output), permit.population());
        GeometryWire.write(RgnPhasePermitInput.frame(output), permit.frame());
        RgnPhasePermitInput.body(output, permit.body());
        RgnPhasePermitInput.observationVersion(output, permit.observationVersion());
        RgnPhasePermitInput.sampledAt(output, permit.sampledAt());
        RgnPhasePermitInput.duration(output, permit.duration());
    }
}
