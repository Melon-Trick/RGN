// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.execution;

import java.util.Objects;
import rgn.coordination.PhaseCoordination;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.internal.jni.motion.avoidance.NativeAvoidance;
import rgn.internal.jni.movement.NativeEngagement;
import rgn.internal.jni.movement.BoundEngagement;
import rgn.internal.jni.navigation.NavigationValues.Problem;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.movement.MovementModel.Candidate;
import rgn.movement.MovementModel.Sample;
import rgn.movement.MovementEngagement;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.Observation;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Event;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.NavigationRecovery;
import rgn.navigation.execution.NavigationStop;
import rgn.navigation.execution.MovementExecution.RegionalFrontier;
import rgn.navigation.execution.MovementExecution.RegionalStop;
import rgn.support.Revision;
import rgn.support.Status;

/** Exact copied execution values. Authority remains inside its actual native owner.
 * No command is applied or replayed by these records. Public factory cutover remains open. */
public final class NativeExecution {
    private NativeExecution() {}
    /** Common command surface of static-plan, incremental-session and steering owners.
     * Values do not apply effects; calls use the existing NativeOwner scope. */
    public interface Owner extends AutoCloseable, NativeAvoidance.EngagementSource {
        default Result execution() { return executionValue(this); }
        default Result propose(Observation observation, double step) {
            return proposeValue(this, Objects.requireNonNull(observation), step);
        }
        /** Borrow this population for this proposal only, under the engaged grant. */
        default Attempt propose(Observation observation, double step,
                                NativeAvoidance.Independent avoidance) {
            return proposeWithInput(this, Objects.requireNonNull(observation), step,
                                    Objects.requireNonNull(avoidance), false, null);
        }
        /** Native engagements/permits remain borrowed; no new physical authority. */
        default Attempt propose(Observation observation, double step,
                                NativeAvoidance.Coordinated avoidance) {
            return proposeWithInput(this, Objects.requireNonNull(observation), step,
                                    Objects.requireNonNull(avoidance), true, null);
        }
        /** Explicit conversion grant; the existing execution grant still owns physical checks. */
        default Attempt propose(Observation observation, double step,
                                NativeAvoidance.Coordinated avoidance,
                                PhaseCoordination.Limits conversion) {
            return proposeWithInput(this, Objects.requireNonNull(observation), step,
                                    Objects.requireNonNull(avoidance), true,
                                    Objects.requireNonNull(conversion));
        }
        default Attempt propose(Observation observation, double step,
                                NativeAvoidance.PermitAttempt avoidance) {
            return proposeWithInput(this, Objects.requireNonNull(observation), step,
                                    Objects.requireNonNull(avoidance), true,
                                    Objects.requireNonNull(avoidance.permit().limits()));
        }
        default Result acknowledge(Receipt receipt) {
            return acknowledgeValue(this, Objects.requireNonNull(receipt));
        }
        default Result requestInterruption() { return interruptValue(this); }
        default Result pending() { return pendingValue(this); }
        default Samples samplePending(long sequence, Revision source, SamplingLimits limits) {
            return samplePendingValue(this, sequence, Objects.requireNonNull(source),
                                      Objects.requireNonNull(limits));
        }
        default NativeEngagement.Build engagement(long maximumHandleBytes) {
            if (maximumHandleBytes < 0)
                throw new IllegalArgumentException("Negative engagement cap");
            return engagementValue(this, maximumHandleBytes);
        }
        default NativeStop.Build stopped(long maximumHandleBytes) {
            return stopped(maximumHandleBytes, false);
        }
        default NativeStop.Build stopped(long maximumHandleBytes, boolean partial) {
            if (maximumHandleBytes < 0)
                throw new IllegalArgumentException("Negative stop cap");
            return stoppedValue(this, maximumHandleBytes, partial);
        }
        default Optional<MovementEngagement> engagement(MovementEngagement.Limits limits) {
            return BoundEngagement.capture(this, limits);
        }
        default Optional<NavigationStop> stopped(NavigationStop.Limits limits) {
            return BoundStop.capture(this, limits);
        }
        /** Configured native sampling cap; reading it grants no work or authority. */
        default long maximumSamplingBytes() { return samplingBytesValue(this); }
        default long regionalResidentBytes() { return regionalBytesValue(this); }
        default Optional<RegionalFrontier> regionalFrontier() {
            return regionalFrontierValue(this);
        }
        default Optional<RegionalStop> regionalStop() { return regionalStopValue(this); }
        /** Transfer only. The public view closes the consumed plan after READY. */
        default MovementStatus stageRegional(NativePlan successor, Revision permit,
                                             long maximumBytes) {
            return stageRegional(successor, permit, maximumBytes, false);
        }
        default MovementStatus stageRegional(NativePlan successor, Revision permit,
                                             long maximumBytes, boolean coordinated) {
            if (maximumBytes < 0)
                throw new IllegalArgumentException("Negative regional allowance");
            return stageRegionalValue(this, Objects.requireNonNull(successor),
                                      Objects.requireNonNull(permit), maximumBytes, coordinated);
        }
        default Result proposeRegionalContinuation(Observation current, Revision permit) {
            return regionalContinuationValue(this, Objects.requireNonNull(current),
                                             Objects.requireNonNull(permit), null);
        }
        default Result proposeCoordinatedRegionalContinuation(Observation current,
                                                              PhaseCoordination.Permit permit,
                                                              Optional<Revision> renewedPermit) {
            return regionalContinuationValue(this, Objects.requireNonNull(current),
                                             renewedPermit.orElse(null),
                                             Objects.requireNonNull(permit));
        }
        @Override void close();
    }
    private static native Result executionValue(Owner source);
    private static native Result proposeValue(Owner source, Observation observation, double step);
    private static native Result acknowledgeValue(Owner source, Receipt receipt);
    private static native Result interruptValue(Owner source);
    private static native Result pendingValue(Owner source);
    private static native Samples samplePendingValue(Owner owner, long sequence, Revision source,
                                                     SamplingLimits limits);
    private static native NativeEngagement.Build engagementValue(Owner source,
                                                                 long maximumHandleBytes);
    private static native NativeStop.Build stoppedValue(Owner source, long maximumHandleBytes,
                                                        boolean partial);
    private static native long samplingBytesValue(Owner source);
    private static native long regionalBytesValue(Owner source);
    private static native Optional<RegionalFrontier> regionalFrontierValue(Owner source);
    private static native Optional<RegionalStop> regionalStopValue(Owner source);
    private static native MovementStatus stageRegionalValue(Owner source, NativePlan successor,
                                                            Revision permit, long maximumBytes,
                                                            boolean coordinated);
    private static native Result regionalContinuationValue(Owner source, Observation current,
                                                           Revision permit,
                                                           PhaseCoordination.Permit coordination);
    public enum AdmissionDisposition { READY, NOT_READY, AUTHORITY_UNRESOLVED, REFUSED }
    public record Policy(Revision revision, long phase, MovementStatus detail,
                         boolean targetChanged, long work, long peakBytes) {}
    public record
        Snapshot(Event event, Phase phase, Authority authority, Issue issue, MovementStatus detail,
                 MovementRefusal refusal, double elapsed, boolean interruptionRequested, long work,
                 long peakSamplingBytes, long movementIndex, double movementElapsed,
                 long peakPreparationBytes, Optional<Policy> policy, boolean recoveryNeeded,
                 Optional<NavigationRecovery.Report> recovery, Optional<Observation> arrival,
                 OptionalLong pendingSequence) {}
    public record Command(Revision execution, long sequence, CommandKind kind, Observation before,
                          Candidate candidate, double begin, double end, boolean phaseFinal,
                          boolean releasesAtPhaseEnd, Optional<Revision> regionalRevision,
                          Optional<Revision> regionalContinuation, Optional<Revision> coordination,
                          Optional<Revision> steeringBoundary) {}
    public record
        Receipt(Revision execution, long sequence, Disposition disposition, Issue issue,
                MovementStatus detail, MovementRefusal refusal, Optional<Observation> observation,
                Optional<Revision> regionalRevision, Optional<Revision> regionalContinuation,
                Optional<Revision> coordination, Optional<Revision> steeringBoundary) {
        public Receipt {
            Objects.requireNonNull(execution);
            Objects.requireNonNull(disposition);
            Objects.requireNonNull(issue);
            Objects.requireNonNull(detail);
            Objects.requireNonNull(refusal);
            Objects.requireNonNull(observation);
            Objects.requireNonNull(regionalRevision);
            Objects.requireNonNull(regionalContinuation);
            Objects.requireNonNull(coordination);
            Objects.requireNonNull(steeringBoundary);
        }
    }
    /** Empty execution means no admitted authority. Inspect phase/event for native outcome;
     * a proposal is never evidence of an applied effect. */
    public record Result(Optional<Snapshot> execution, Optional<Command> command,
                         Optional<Throwable> failure) {}
    /** Conversion status is distinct from the actual execution phase/problem. */
    public record
        Attempt(Status status, Result outcome, long conversionWork, long conversionPeakBytes) {}
    private static native Attempt proposeWithInput(Owner owner, Observation observation,
                                                   double step, Object avoidance,
                                                   boolean coordinated,
                                                   PhaseCoordination.Limits conversion);
    public record Admission(Status status, AdmissionDisposition disposition, boolean committed,
                            Problem problem, long work, long controlBytes,
                            Optional<Snapshot> execution, Optional<Throwable> failure) {}
    public record SamplingLimits(long work, long scratchBytes) {
        public SamplingLimits {
            if (work < 0 || scratchBytes < 0)
                throw new IllegalArgumentException("Negative sampling limit");
        }
    }
    public record
        Samples(Status status, MovementStatus detail, long work, long peakBytes,
                Optional<Sample> begin, Optional<Sample> end, Optional<Throwable> failure) {}
}
