// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.Optional;
import rgn.GroundPlanner.Plan;
import rgn.PhaseCoordination.Permit;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnAvoidanceAttempt;
import rgn.internal.ffm.RgnAvoidanceVelocityPlane;
import rgn.internal.ffm.RgnExecutionCommand;
import rgn.internal.ffm.RgnExecutionProposalDetails;
import rgn.internal.ffm.RgnExecutionReceipt;
import rgn.internal.ffm.RgnExecutionReport;
import rgn.internal.ffm.RgnExecutionSamples;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnObservation;
import rgn.internal.ffm.RgnRegionalExecutionFrontier;
import rgn.internal.ffm.RgnRegionalStopped;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.avoidance.NativeAvoidanceSnapshot;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.movement.MovementPhase;
import rgn.movement.Observation;
import rgn.support.Revision;
import rgn.support.Status;

import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** The plan's single authority. Commands describe effects for the host to apply. */
public final class GroundExecution {
    public enum Phase implements WireValue {
        READY(RgnNative.rgnExecReady()),
        ACTIVE(RgnNative.rgnExecActive()),
        AWAITING_RECEIPT(RgnNative.rgnExecAwaitingReceipt()),
        NEEDS_INTERRUPTION(RgnNative.rgnExecNeedsInterruption()),
        COMPLETED(RgnNative.rgnExecCompleted()),
        INTERRUPTED(RgnNative.rgnExecInterrupted()),
        FAILED(RgnNative.rgnExecFailed());

        private final int wire;

        Phase(int wire) {
            this.wire = wire;
        }

        @Override
        public int wire() {
            return wire;
        }
    }

    public enum Authority implements WireValue {
        FREE(RgnNative.rgnAuthorityFree()),
        OWNED(RgnNative.rgnAuthorityOwned()),
        UNKNOWN(RgnNative.rgnAuthorityUnknown());

        private final int wire;

        Authority(int wire) {
            this.wire = wire;
        }

        @Override
        public int wire() {
            return wire;
        }
    }

    public enum CommandKind implements WireValue {
        BEGIN(RgnNative.rgnCommandBegin()),
        ADVANCE(RgnNative.rgnCommandAdvance()),
        INTERRUPT(RgnNative.rgnCommandInterrupt()),
        TRANSITION(RgnNative.rgnCommandTransition());

        private final int wire;

        CommandKind(int wire) {
            this.wire = wire;
        }

        @Override
        public int wire() {
            return wire;
        }
    }

    public enum Disposition implements WireValue {
        APPLIED(RgnNative.rgnReceiptApplied()),
        DECLINED(RgnNative.rgnReceiptDeclined()),
        UNKNOWN(RgnNative.rgnReceiptUnknown());

        private final int wire;

        Disposition(int wire) {
            this.wire = wire;
        }

        @Override
        public int wire() {
            return wire;
        }
    }

    public enum Issue implements WireValue {
        NONE(RgnNative.rgnIssueNone()),
        INVALID_SETTINGS(RgnNative.rgnIssueInvalidSettings()),
        INVALID_INPUT(RgnNative.rgnIssueInvalidInput()),
        STALE_OBSERVATION(RgnNative.rgnIssueStaleObservation()),
        DEVIATION(RgnNative.rgnIssueDeviation()),
        OWNERSHIP(RgnNative.rgnIssueOwnership()),
        OUTCOME_UNKNOWN(RgnNative.rgnIssueOutcomeUnknown()),
        INVALID_RECEIPT(RgnNative.rgnIssueInvalidReceipt()),
        MOVEMENT_FAILURE(RgnNative.rgnIssueMovementFailure()),
        DECLINED(RgnNative.rgnIssueDeclined());

        private final int wire;

        Issue(int wire) {
            this.wire = wire;
        }

        @Override
        public int wire() {
            return wire;
        }
    }

    public enum Event implements WireValue {
        NONE(RgnNative.rgnEventNone()),
        COMMAND_READY(RgnNative.rgnEventCommandReady()),
        AWAITING_RECEIPT(RgnNative.rgnEventAwaitingReceipt()),
        BEGAN(RgnNative.rgnEventBegan()),
        ADVANCED(RgnNative.rgnEventAdvanced()),
        COMPLETED(RgnNative.rgnEventCompleted()),
        INTERRUPTION_REQUESTED(RgnNative.rgnEventInterruptionRequested()),
        INTERRUPTED(RgnNative.rgnEventInterrupted()),
        DECLINED(RgnNative.rgnEventDeclined()),
        FAILED(RgnNative.rgnEventFailed()),
        IGNORED(RgnNative.rgnEventIgnored());

        private final int wire;

        Event(int wire) {
            this.wire = wire;
        }

        @Override
        public int wire() {
            return wire;
        }
    }

    interface WireValue {
        int wire();
    }

    public record Command(Revision execution, long sequence, CommandKind kind,
                          Observation before, MovementPhase phase, double begin, double end,
                          boolean phaseFinal, boolean releasesAtPhaseEnd, Optional<Revision> regionalRevision,
                          Optional<Revision> regionalContinuation, Optional<Revision> coordination,
                          Optional<Revision> steeringBoundary) {
        public Command(Revision execution, long sequence, CommandKind kind, Observation before,
                       MovementPhase phase, double begin, double end, boolean phaseFinal,
                       boolean releasesAtPhaseEnd, Optional<Revision> regionalRevision,
                       Optional<Revision> regionalContinuation, Optional<Revision> coordination) {
            this(execution, sequence, kind, before, phase, begin, end, phaseFinal, releasesAtPhaseEnd,
                regionalRevision, regionalContinuation, coordination, Optional.empty());
        }

        public Command(Revision execution, long sequence, CommandKind kind, Observation before,
                       MovementPhase phase, double begin, double end, boolean phaseFinal,
                       boolean releasesAtPhaseEnd, Optional<Revision> regionalRevision,
                       Optional<Revision> regionalContinuation) {
            this(execution, sequence, kind, before, phase, begin, end, phaseFinal, releasesAtPhaseEnd,
                regionalRevision, regionalContinuation, Optional.empty());
        }

        public Command(Revision execution, long sequence, CommandKind kind, Observation before,
                       MovementPhase phase, double begin, double end, boolean phaseFinal,
                       boolean releasesAtPhaseEnd, Optional<Revision> regionalRevision) {
            this(execution, sequence, kind, before, phase, begin, end, phaseFinal, releasesAtPhaseEnd,
                regionalRevision, Optional.empty());
        }

        public Command(Revision execution, long sequence, CommandKind kind, Observation before,
                       MovementPhase phase, double begin, double end, boolean phaseFinal,
                       boolean releasesAtPhaseEnd) {
            this(execution, sequence, kind, before, phase, begin, end, phaseFinal, releasesAtPhaseEnd, Optional.empty());
        }

        public boolean finalAdvance() {
            return phaseFinal && releasesAtPhaseEnd;
        }
    }
    public record Receipt(Revision execution, long sequence, Disposition disposition,
                          Issue issue, Status movement, Optional<Observation> observation,
                          Optional<Revision> regionalRevision, Optional<Revision> regionalContinuation,
                          Optional<Revision> coordination, Optional<Revision> steeringBoundary) {
        public Receipt(Revision execution, long sequence, Disposition disposition, Issue issue,
                       Status movement, Optional<Observation> observation, Optional<Revision> regionalRevision,
                       Optional<Revision> regionalContinuation, Optional<Revision> coordination) {
            this(execution, sequence, disposition, issue, movement, observation, regionalRevision,
                regionalContinuation, coordination, Optional.empty());
        }

        public Receipt(Revision execution, long sequence, Disposition disposition, Issue issue,
                       Status movement, Optional<Observation> observation, Optional<Revision> regionalRevision,
                       Optional<Revision> regionalContinuation) {
            this(execution, sequence, disposition, issue, movement, observation, regionalRevision,
                regionalContinuation, Optional.empty());
        }

        public Receipt(Revision execution, long sequence, Disposition disposition, Issue issue,
                       Status movement, Optional<Observation> observation, Optional<Revision> regionalRevision) {
            this(execution, sequence, disposition, issue, movement, observation, regionalRevision, Optional.empty());
        }

        public Receipt(Revision execution, long sequence, Disposition disposition, Issue issue,
                       Status movement, Optional<Observation> observation) {
            this(execution, sequence, disposition, issue, movement, observation, Optional.empty());
        }
    }
    public record Report(Event event, Phase phase, Authority authority, Issue issue,
                         Status movement, long work, long movementIndex, long pendingSequence,
                         double elapsed, double movementElapsed, boolean interruptionRequested,
                         Optional<Observation> arrival) {}
    public record Proposal(Report report, Optional<Command> command) {}
    public record CoordinatedProposal(Proposal proposal, long conversionWork, long conversionPeakBytes) {}
    public record RegionalFrontier(Revision permit, boolean recoveryNeeded) {}
    public record RegionalStop(Observation observation, long topologyIdentity, long destination) {}
    public record Reference(Vec3 position, Vec3 velocity, Vec3 acceleration, long hostState) {}
    public record References(Reference begin, Reference end) {}
    public record SampleResult(Status status, long work, Optional<References> references) {}

    public static final class ExecutionException extends IllegalStateException {
        private final Status status;

        /** Construct a diagnostic; it grants no execution capability. */
        public ExecutionException(Status status, Throwable cause) {
            super("Ground execution: " + status, cause);
            this.status = status;
        }

        public Status status() {
            return status;
        }
    }

    private final Plan plan;
    private final MemorySegment handle;
    private final MemorySegment revision;
    private final MemorySegment boundaryRevision;
    private final MemorySegment observation;
    private final MemorySegment receipt;
    private final MemorySegment command;
    private final MemorySegment proposalDetails;
    private final MemorySegment avoidance;
    private final MemorySegment velocityPlane;
    private final MemorySegment output;
    private final MemorySegment samples;
    private Report report;

    GroundExecution(Plan plan, MemorySegment handle, Arena lifetime) {
        this.plan = plan;
        this.handle = handle;
        revision = RgnRevision.allocate(lifetime);
        boundaryRevision = RgnRevision.allocate(lifetime);
        observation = RgnObservation.allocate(lifetime);
        receipt = RgnExecutionReceipt.allocate(lifetime);
        proposalDetails = RgnExecutionProposalDetails.allocate(lifetime);
        command = RgnExecutionProposalDetails.command(proposalDetails);
        avoidance = RgnAvoidanceAttempt.allocate(lifetime);
        velocityPlane = RgnAvoidanceVelocityPlane.allocate(lifetime);
        output = RgnExecutionReport.allocate(lifetime);
        samples = RgnExecutionSamples.allocate(lifetime);
    }

    void admit(Revision identity) {
        GroundWire.write(revision, identity);
        finish(RgnNative.rgnExecutionAdmit(handle, revision, output));
    }

    Report readNativeReport(MemorySegment nativeReport) {
        report = ExecutionWire.report(nativeReport);
        return report;
    }

    public Report report() {
        plan.requireOpen();
        return report;
    }

    MemorySegment planHandle() {
        plan.requireOpen();
        return handle;
    }

    public Proposal propose(Observation current, double step) {
        return propose(current, step, MemorySegment.NULL, 0, false, null, MemorySegment.NULL);
    }

    /**
     * Borrow a population for phase preparation. The self envelope must cover the
     * whole oriented phase relative to the body's reference point.
     */
    public Proposal proposeAvoiding(Observation current, double step, AvoidanceSnapshot snapshot,
                                    long selfIndex, boolean selfHullCoversPhase) {
        return proposeAvoiding(current, step, snapshot, selfIndex, selfHullCoversPhase, null);
    }

    public record AvoidancePlane(Vec3 normal, double offset, double maximumResidual) {}

    /** Restrict the proposed terminal velocity to an optional host capability plane. */
    public Proposal proposeAvoiding(Observation current, double step, AvoidanceSnapshot snapshot,
                                    long selfIndex, boolean selfHullCoversPhase, AvoidancePlane plane) {
        return propose(current, step, NativeAvoidanceSnapshot.handle(snapshot), selfIndex, selfHullCoversPhase, plane, MemorySegment.NULL);
    }

    /** Prepare one phase using applied peer programs. The host protects the permit before applying an effect. */
    public CoordinatedProposal proposeCoordinated(Observation current, double step, AvoidanceSnapshot snapshot,
                                                   long selfIndex, boolean selfHullCoversPhase,
                                                   AvoidancePlane plane, Permit permit) {
        plan.requireOpen();
        var population = NativeAvoidanceSnapshot.handle(snapshot);
        try (var call = Arena.ofConfined()) {
            var input = PhaseCoordination.write(call, permit);
            var proposal = propose(current, step, population, selfIndex, selfHullCoversPhase, plane, input);
            return new CoordinatedProposal(proposal, RgnExecutionProposalDetails.conversionWork(proposalDetails),
                RgnExecutionProposalDetails.conversionPeakBytes(proposalDetails));
        }
    }

    private Proposal propose(Observation current, double step, MemorySegment snapshot,
                             long selfIndex, boolean selfHullCoversPhase, AvoidancePlane plane, MemorySegment permit) {
        if (selfIndex < 0) {
            throw new IllegalArgumentException("Avoidance actor index must be nonnegative");
        }
        plan.enterNative();
        try {
            ExecutionWire.write(observation, current);
            var attempt = MemorySegment.NULL;
            if (!snapshot.equals(MemorySegment.NULL)) {
                attempt = avoidance;
                RgnAvoidanceAttempt.snapshot(attempt, snapshot);
                RgnAvoidanceAttempt.selfIndex(attempt, selfIndex);
                RgnAvoidanceAttempt.selfHullCoversPhase(attempt, selfHullCoversPhase ? 1 : 0);
                RgnAvoidanceAttempt.permit(attempt, permit);
                RgnAvoidanceAttempt.velocityPlane(attempt, MemorySegment.NULL);
                if (plane != null) {
                    GroundWire.write(RgnAvoidanceVelocityPlane.normal(velocityPlane), plane.normal());
                    RgnAvoidanceVelocityPlane.offset(velocityPlane, plane.offset());
                    RgnAvoidanceVelocityPlane.maximumResidual(velocityPlane, plane.maximumResidual());
                    RgnAvoidanceAttempt.velocityPlane(attempt, velocityPlane);
                }
            }
            return finishProposal(RgnNative.rgnExecutionProposeWithBoundary(handle, observation, step, attempt,
                proposalDetails, boundaryRevision, output),
                ExecutionWire.readRevision(RgnExecutionProposalDetails.coordination(proposalDetails)),
                ExecutionWire.readRevision(boundaryRevision));
        } finally {
            if (!snapshot.equals(MemorySegment.NULL)) {
                RgnAvoidanceAttempt.snapshot(avoidance, MemorySegment.NULL);
                RgnAvoidanceAttempt.permit(avoidance, MemorySegment.NULL);
            }
            plan.leaveNative();
        }
    }

    /** Read the settled boundary. A newer observation may differ from the last receipt. */
    public Optional<RegionalFrontier> regionalFrontier() {
        plan.enterNative();
        try (var call = Arena.ofConfined()) {
            var frontier = RgnRegionalExecutionFrontier.allocate(call);
            var status = NativeStatus.decode(RgnNative.rgnRegionalExecutionFrontier(handle, frontier));
            return switch (status) {
                case READY -> Optional.of(new RegionalFrontier(
                    GroundWire.revision(RgnRegionalExecutionFrontier.permit(frontier)),
                    RgnRegionalExecutionFrontier.recoveryNeeded(frontier) != 0));
                case ABSENT -> Optional.empty();
                default -> throw new ExecutionException(status, plan.callbackFailure());
            };
        } finally {
            plan.leaveNative();
        }
    }

    /** The confirmed stop and original destination, available after the window is released. */
    public Optional<RegionalStop> regionalStop() {
        plan.enterNative();
        try (var call = Arena.ofConfined()) {
            var stopped = RgnRegionalStopped.allocate(call);
            var status = NativeStatus.decode(RgnNative.rgnRegionalExecutionStopped(handle, stopped));
            return switch (status) {
                case READY -> Optional.of(new RegionalStop(ExecutionWire.observation(RgnRegionalStopped.observation(stopped)),
                    RgnRegionalStopped.topologyIdentity(stopped), RgnRegionalStopped.destination(stopped)));
                case ABSENT -> Optional.empty();
                default -> throw new ExecutionException(status, plan.callbackFailure());
            };
        } finally {
            plan.leaveNative();
        }
    }

    /** Reprepare the first incoming phase under the current authority and grant. */
    public Proposal proposeRegionalContinuation(Observation current, Revision renewedPermit) {
        plan.enterNative();
        try {
            ExecutionWire.write(observation, current);
            GroundWire.write(revision, renewedPermit);
            return finishProposal(RgnNative.rgnRegionalExecutionProposeContinuation(handle, observation, revision,
                command, output));
        } finally {
            plan.leaveNative();
        }
    }

    private Proposal finishProposal(int status) {
        return finishProposal(status, Optional.empty(), Optional.empty());
    }

    private Proposal finishProposal(int status, Optional<Revision> coordination, Optional<Revision> boundary) {
        var update = finish(status);
        var issued = RgnExecutionCommand.sequence(command) == 0 ? Optional.<Command>empty()
            : Optional.of(ExecutionWire.command(command, coordination, boundary));
        return new Proposal(update, issued);
    }

    /** Stage one successor. READY transfers its window and closes the consumed plan. */
    public Status stageRegional(Plan successor, Revision permit, long maximumRegionalBytes) {
        Objects.requireNonNull(successor);
        Objects.requireNonNull(permit);
        if (maximumRegionalBytes < 0) {
            throw new IllegalArgumentException("Negative regional memory limit");
        }
        if (successor == plan) {
            return Status.INVALID;
        }
        Status status;
        plan.enterNative();
        try {
            successor.enterNative();
            try {
                GroundWire.write(revision, permit);
                status = NativeStatus.decode(RgnNative.rgnRegionalExecutionStage(handle, successor.handle(),
                    revision, maximumRegionalBytes));
                if (plan.callbackFailure() != null) {
                    throw new ExecutionException(status, plan.callbackFailure());
                }
            } finally {
                successor.leaveNative();
            }
        } finally {
            plan.leaveNative();
        }
        if (status == Status.READY) {
            successor.close();
        }
        return status;
    }

    /** Payload retained by the current and staged windows under this authority. */
    public long regionalResidentBytes() {
        plan.enterNative();
        try (var call = Arena.ofConfined()) {
            var bytes = call.allocate(JAVA_LONG);
            var status = NativeStatus.decode(RgnNative.rgnRegionalExecutionResidentBytes(handle, bytes));
            if (status != Status.READY) {
                throw new ExecutionException(status, plan.callbackFailure());
            }
            return bytes.get(JAVA_LONG, 0);
        } finally {
            plan.leaveNative();
        }
    }

    /** The host supplies the actual observed outcome, including an explicit unknown outcome. */
    public Report acknowledge(Receipt result) {
        plan.enterNative();
        try {
            ExecutionWire.write(receipt, result);
            var permit = MemorySegment.NULL;
            if (result.coordination().isPresent()) {
                GroundWire.write(revision, result.coordination().orElseThrow());
                permit = revision;
            }
            var boundary = MemorySegment.NULL;
            if (result.steeringBoundary().isPresent()) {
                GroundWire.write(boundaryRevision, result.steeringBoundary().orElseThrow());
                boundary = boundaryRevision;
            }
            return finish(RgnNative.rgnExecutionAcknowledgeWithBoundary(handle, receipt, permit, boundary, output));
        } finally {
            plan.leaveNative();
        }
    }

    public Report requestInterruption() {
        plan.enterNative();
        try {
            return finish(RgnNative.rgnExecutionInterrupt(handle, output));
        } finally {
            plan.leaveNative();
        }
    }

    /** Read a pending advance's references under a separate, explicit host grant. */
    public SampleResult samplePending(long sequence, Revision currentSource, long maximumWork) {
        if (maximumWork < 0) {
            throw new IllegalArgumentException("Negative host work grant");
        }
        plan.enterNative();
        try {
            GroundWire.write(revision, currentSource);
            RgnExecutionSamples.work(samples, 0);
            var status = NativeStatus.decode(RgnNative.rgnExecutionSample(handle, sequence, revision,
                maximumWork, samples));
            return ExecutionWire.samples(samples, status);
        } finally {
            plan.leaveNative();
        }
    }

    private Report finish(int code) {
        var status = NativeStatus.decode(code);
        if (status != Status.READY) {
            throw new ExecutionException(status, plan.callbackFailure());
        }
        report = ExecutionWire.report(output);
        if (plan.callbackFailure() != null) {
            throw new ExecutionException(Status.CALLBACK_FAILURE, plan.callbackFailure());
        }
        return report;
    }
}
