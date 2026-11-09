// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;


import java.lang.foreign.MemorySegment;
import java.util.Optional;
import rgn.GroundExecution.Authority;
import rgn.GroundExecution.Command;
import rgn.GroundExecution.CommandKind;
import rgn.GroundExecution.Event;
import rgn.GroundExecution.Issue;
import rgn.GroundExecution.Observation;
import rgn.GroundExecution.Phase;
import rgn.GroundExecution.Receipt;
import rgn.GroundExecution.Reference;
import rgn.GroundExecution.References;
import rgn.GroundExecution.Report;
import rgn.GroundExecution.SampleResult;
import rgn.GroundExecution.WireValue;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Revision;
import rgn.internal.ffm.RgnExecutionCommand;
import rgn.internal.ffm.RgnExecutionReceipt;
import rgn.internal.ffm.RgnExecutionReport;
import rgn.internal.ffm.RgnExecutionSamples;
import rgn.internal.ffm.RgnObservation;
import rgn.internal.ffm.RgnReferenceSample;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.transport.NativeStatus;

final class ExecutionWire {
    private static final Authority[] AUTHORITIES = Authority.values();
    private static final CommandKind[] KINDS = CommandKind.values();
    private static final Event[] EVENTS = Event.values();
    private static final Issue[] ISSUES = Issue.values();
    private static final Phase[] PHASES = Phase.values();

    private ExecutionWire() {}

    static void write(MemorySegment output, Observation value) {
        GroundWire.write(RgnObservation.source(output), value.source());
        GroundWire.write(RgnObservation.state(output), value.state());
        RgnObservation.body(output, value.body());
        RgnObservation.version(output, value.version());
        RgnObservation.time(output, value.time());
        RgnObservation.hasOwner(output, value.owner().isPresent() ? 1 : 0);
        if (value.owner().isPresent()) {
            GroundWire.write(RgnObservation.owner(output), value.owner().get());
        }
    }

    static void write(MemorySegment output, Receipt value) {
        GroundWire.write(RgnExecutionReceipt.execution(output), value.execution());
        RgnExecutionReceipt.sequence(output, value.sequence());
        RgnExecutionReceipt.disposition(output, value.disposition().wire());
        RgnExecutionReceipt.issue(output, value.issue().wire());
        RgnExecutionReceipt.movement(output, NativeStatus.encode(value.movement()));
        RgnExecutionReceipt.hasObservation(output, value.observation().isPresent() ? 1 : 0);
        if (value.observation().isPresent()) {
            write(RgnExecutionReceipt.observation(output), value.observation().get());
        }
        writeRevision(RgnExecutionReceipt.regionalRevision(output), value.regionalRevision());
        writeRevision(RgnExecutionReceipt.regionalContinuation(output), value.regionalContinuation());
    }

    private static void writeRevision(MemorySegment output, Optional<Revision> revision) {
        output.fill((byte) 0);
        revision.ifPresent(value -> GroundWire.write(output, value));
    }

    static Optional<Revision> readRevision(MemorySegment value) {
        return RgnRevision.identity(value) == 0 ? Optional.empty() : Optional.of(GroundWire.revision(value));
    }

    static Observation observation(MemorySegment value) {
        var owner = RgnObservation.hasOwner(value) == 0 ? Optional.<GroundRequest.Revision>empty()
            : Optional.of(GroundWire.revision(RgnObservation.owner(value)));
        return new Observation(RgnObservation.body(value),
            GroundWire.revision(RgnObservation.source(value)), RgnObservation.version(value),
            RgnObservation.time(value), GroundWire.state(RgnObservation.state(value)), owner);
    }

    static Command command(MemorySegment value, Optional<Revision> coordination) {
        return command(value, coordination, Optional.empty());
    }

    static Command command(MemorySegment value, Optional<Revision> coordination, Optional<Revision> boundary) {
        return new Command(GroundWire.revision(RgnExecutionCommand.execution(value)),
            RgnExecutionCommand.sequence(value), decode(RgnExecutionCommand.kind(value), KINDS),
            observation(RgnExecutionCommand.before(value)),
            GroundWire.phase(RgnExecutionCommand.phase(value)), RgnExecutionCommand.begin(value),
            RgnExecutionCommand.end(value), RgnExecutionCommand.phaseFinal(value) != 0,
            RgnExecutionCommand.releasesAtPhaseEnd(value) != 0,
            readRevision(RgnExecutionCommand.regionalRevision(value)),
            readRevision(RgnExecutionCommand.regionalContinuation(value)), coordination, boundary);
    }

    static Report report(MemorySegment value) {
        var arrival = RgnExecutionReport.hasArrival(value) == 0 ? Optional.<Observation>empty()
            : Optional.of(observation(RgnExecutionReport.arrival(value)));
        return new Report(decode(RgnExecutionReport.event(value), EVENTS),
            decode(RgnExecutionReport.phase(value), PHASES),
            decode(RgnExecutionReport.authority(value), AUTHORITIES),
            decode(RgnExecutionReport.issue(value), ISSUES),
            NativeStatus.decode(RgnExecutionReport.movement(value)), RgnExecutionReport.work(value),
            RgnExecutionReport.movementIndex(value), RgnExecutionReport.pendingSequence(value),
            RgnExecutionReport.elapsed(value), RgnExecutionReport.movementElapsed(value),
            RgnExecutionReport.interruptionRequested(value) != 0, arrival);
    }

    static SampleResult samples(MemorySegment value, Status status) {
        var references = status == Status.READY
            ? Optional.of(new References(reference(RgnExecutionSamples.begin(value)),
                reference(RgnExecutionSamples.end(value)))) : Optional.<References>empty();
        return new SampleResult(status, RgnExecutionSamples.work(value), references);
    }

    static Reference reference(MemorySegment value) {
        return new Reference(GroundWire.point(RgnReferenceSample.position(value)),
            GroundWire.point(RgnReferenceSample.velocity(value)),
            GroundWire.point(RgnReferenceSample.acceleration(value)),
            RgnReferenceSample.hostState(value));
    }

    private static <T extends WireValue> T decode(int code, T[] values) {
        for (var value : values) {
            if (value.wire() == code) {
                return value;
            }
        }
        throw new LinkageError("Unknown RGN execution code " + code);
    }
}
