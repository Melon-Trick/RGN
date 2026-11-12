// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.navigation;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.Optional;
import rgn.coordination.PhaseCoordination.Permit;
import rgn.internal.ffm.RgnAvoidanceAttempt;
import rgn.internal.ffm.RgnAvoidanceVelocityPlane;
import rgn.internal.ffm.RgnExecutionCommand;
import rgn.internal.ffm.RgnExecutionProposalDetails;
import rgn.internal.ffm.RgnExecutionReceipt;
import rgn.navigation.execution.NavigationStop;
import rgn.internal.ffm.RgnExecutionReport;
import rgn.internal.ffm.RgnExecutionSamples;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnObservation;
import rgn.internal.ffm.RgnRegionalExecutionFrontier;
import rgn.internal.ffm.RgnRegionalStopped;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.avoidance.NativeAvoidanceSnapshot;
import rgn.internal.transport.execution.ExecutionWire;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.movement.Observation;
import rgn.movement.MovementEngagement;
import rgn.internal.runtime.movement.NativeMovementEngagement;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;
import rgn.support.Status;

import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** Internal execution view; native buffers and lifetime remain with its single plan. */
public final class NativeExecution implements MovementExecution {
    private final NativePlan plan;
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

    NativeExecution(NativePlan plan, MemorySegment handle, Arena lifetime) {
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
        GeometryWire.write(revision, identity);
        finish(RgnNative.rgnExecutionAdmit(handle, revision, output));
    }

    @Override
    public Optional<MovementEngagement> engagement(MovementEngagement.Limits limits) {
        plan.enterNative();
        try {
            return NativeMovementEngagement.capture(handle, limits);
        } finally {
            plan.leaveNative();
        }
    }

    Report readNativeReport(MemorySegment nativeReport) {
        report = ExecutionWire.report(nativeReport);
        return report;
    }

    @Override
    public Optional<NavigationStop> stopped(NavigationStop.Limits limits) {
        plan.enterNative();
        try {
            return NativeNavigationStop.capture(handle, limits);
        } finally {
            plan.leaveNative();
        }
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

    /** Restrict the proposed terminal velocity to an optional host capability plane. */
    public Proposal proposeAvoiding(Observation current, double step, AvoidanceSnapshot snapshot,
                                    long selfIndex, boolean selfHullCoversPhase,
                                    AvoidancePlane plane) {
        return propose(current, step, NativeAvoidanceSnapshot.handle(snapshot), selfIndex,
                       selfHullCoversPhase, plane, MemorySegment.NULL);
    }

    /** Prepare one phase using applied peer programs. The host protects the permit before applying an effect. */
    public CoordinatedProposal proposeCoordinated(Observation current, double step,
                                                  AvoidanceSnapshot snapshot, long selfIndex,
                                                  boolean selfHullCoversPhase, AvoidancePlane plane,
                                                  Permit permit) {
        plan.requireOpen();
        var population = NativeAvoidanceSnapshot.handle(snapshot);
        try (var call = Arena.ofConfined()) {
            var input = ExecutionWire.writePermit(call, permit);
            var proposal =
                propose(current, step, population, selfIndex, selfHullCoversPhase, plane, input);
            return new CoordinatedProposal(
                proposal, RgnExecutionProposalDetails.conversionWork(proposalDetails),
                RgnExecutionProposalDetails.conversionPeakBytes(proposalDetails));
        }
    }

    private Proposal propose(Observation current, double step, MemorySegment snapshot,
                             long selfIndex, boolean selfHullCoversPhase, AvoidancePlane plane,
                             MemorySegment permit) {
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
                    GeometryWire.write(RgnAvoidanceVelocityPlane.normal(velocityPlane),
                                       plane.normal());
                    RgnAvoidanceVelocityPlane.offset(velocityPlane, plane.offset());
                    RgnAvoidanceVelocityPlane.maximumResidual(velocityPlane,
                                                              plane.maximumResidual());
                    RgnAvoidanceAttempt.velocityPlane(attempt, velocityPlane);
                }
            }
            return finishProposal(
                RgnNative.rgnExecutionProposeWithBoundary(
                    handle, observation, step, attempt, proposalDetails, boundaryRevision, output),
                ExecutionWire.readRevision(
                    RgnExecutionProposalDetails.coordination(proposalDetails)),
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
            var status =
                NativeStatus.decode(RgnNative.rgnRegionalExecutionFrontier(handle, frontier));
            return switch (status) {
                case READY ->
                    Optional.of(new RegionalFrontier(
                        GeometryWire.revision(RgnRegionalExecutionFrontier.permit(frontier)),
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
            var status =
                NativeStatus.decode(RgnNative.rgnRegionalExecutionStopped(handle, stopped));
            return switch (status) {
                case READY ->
                    Optional.of(new RegionalStop(
                        ExecutionWire.observation(RgnRegionalStopped.observation(stopped)),
                        RgnRegionalStopped.topologyIdentity(stopped),
                        RgnRegionalStopped.destination(stopped)));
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
            GeometryWire.write(revision, renewedPermit);
            return finishProposal(RgnNative.rgnRegionalExecutionProposeContinuation(
                handle, observation, revision, command, output));
        } finally {
            plan.leaveNative();
        }
    }

    private Proposal finishProposal(int status) {
        return finishProposal(status, Optional.empty(), Optional.empty());
    }

    private Proposal finishProposal(int status, Optional<Revision> coordination,
                                    Optional<Revision> boundary) {
        var update = finish(status);
        var issued = RgnExecutionCommand.sequence(command) == 0
                         ? Optional.<Command>empty()
                         : Optional.of(ExecutionWire.command(command, coordination, boundary));
        return new Proposal(update, issued);
    }

    /** Stage one successor. READY transfers its window and closes the consumed plan. */
    public Status stageRegional(NavigationPlan successor, Revision permit,
                                long maximumRegionalBytes) {
        Objects.requireNonNull(successor);
        Objects.requireNonNull(permit);
        if (maximumRegionalBytes < 0) {
            throw new IllegalArgumentException("Negative regional memory limit");
        }
        if (successor == plan) {
            return Status.INVALID;
        }
        var next = NativePlan.require(successor);
        Status status;
        plan.enterNative();
        try {
            next.enterNative();
            try {
                GeometryWire.write(revision, permit);
                status = NativeStatus.decode(RgnNative.rgnRegionalExecutionStage(
                    handle, next.handle(), revision, maximumRegionalBytes));
                if (plan.callbackFailure() != null) {
                    throw new ExecutionException(status, plan.callbackFailure());
                }
            } finally {
                next.leaveNative();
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
            var status =
                NativeStatus.decode(RgnNative.rgnRegionalExecutionResidentBytes(handle, bytes));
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
                GeometryWire.write(revision, result.coordination().orElseThrow());
                permit = revision;
            }
            var boundary = MemorySegment.NULL;
            if (result.steeringBoundary().isPresent()) {
                GeometryWire.write(boundaryRevision, result.steeringBoundary().orElseThrow());
                boundary = boundaryRevision;
            }
            return finish(RgnNative.rgnExecutionAcknowledgeWithBoundary(handle, receipt, permit,
                                                                        boundary, output));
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
            GeometryWire.write(revision, currentSource);
            RgnExecutionSamples.work(samples, 0);
            var status = NativeStatus.decode(
                RgnNative.rgnExecutionSample(handle, sequence, revision, maximumWork, samples));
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
    static NativeExecution require(MovementExecution execution) {
        if (!(execution instanceof NativeExecution nativeExecution))
            throw new IllegalArgumentException("An RGN-owned movement execution is required");
        return nativeExecution;
    }

    public static MemorySegment planHandle(MovementExecution execution) {
        return require(execution).planHandle();
    }

    public static Report readNativeReport(MovementExecution execution, MemorySegment report) {
        return require(execution).readNativeReport(report);
    }
}
