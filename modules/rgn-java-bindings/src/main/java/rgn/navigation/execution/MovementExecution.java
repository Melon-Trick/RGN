// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.execution;

import java.util.Optional;
import rgn.coordination.PhaseCoordination.Permit;
import rgn.geometry.Vec3;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.movement.MovementPhase;
import rgn.movement.Observation;
import rgn.movement.MovementEngagement;
import rgn.navigation.NavigationPlan;
import rgn.support.Revision;
import rgn.support.Status;

/**
 * The plan/session/phase's single observed execution authority.
 * Its owning scope controls lifetime; there is no independent close or raw native token.
 */
public interface MovementExecution {
    public enum Phase {
        READY,
        ACTIVE,
        AWAITING_RECEIPT,
        NEEDS_INTERRUPTION,
        COMPLETED,
        INTERRUPTED,
        FAILED
    }

    public enum Authority { FREE, OWNED, UNKNOWN }

    public enum CommandKind { BEGIN, ADVANCE, INTERRUPT, TRANSITION, RETARGET }

    public enum Disposition { APPLIED, DECLINED, UNKNOWN }

    public enum Issue {
        NONE,
        INVALID_SETTINGS,
        INVALID_INPUT,
        STALE_OBSERVATION,
        DEVIATION,
        OWNERSHIP,
        OUTCOME_UNKNOWN,
        INVALID_RECEIPT,
        MOVEMENT_FAILURE,
        DECLINED
    }

    public enum Event {
        NONE,
        COMMAND_READY,
        AWAITING_RECEIPT,
        BEGAN,
        ADVANCED,
        COMPLETED,
        INTERRUPTION_REQUESTED,
        INTERRUPTED,
        DECLINED,
        FAILED,
        IGNORED
    }

    public record Command(Revision execution, long sequence, CommandKind kind, Observation before,
                          MovementPhase phase, double begin, double end, boolean phaseFinal,
                          boolean releasesAtPhaseEnd, Optional<Revision> regionalRevision,
                          Optional<Revision> regionalContinuation, Optional<Revision> coordination,
                          Optional<Revision> steeringBoundary) {
        public Command(Revision execution, long sequence, CommandKind kind, Observation before,
                       MovementPhase phase, double begin, double end, boolean phaseFinal,
                       boolean releasesAtPhaseEnd, Optional<Revision> regionalRevision,
                       Optional<Revision> regionalContinuation, Optional<Revision> coordination) {
            this(execution, sequence, kind, before, phase, begin, end, phaseFinal,
                 releasesAtPhaseEnd, regionalRevision, regionalContinuation, coordination,
                 Optional.empty());
        }

        public Command(Revision execution, long sequence, CommandKind kind, Observation before,
                       MovementPhase phase, double begin, double end, boolean phaseFinal,
                       boolean releasesAtPhaseEnd, Optional<Revision> regionalRevision,
                       Optional<Revision> regionalContinuation) {
            this(execution, sequence, kind, before, phase, begin, end, phaseFinal,
                 releasesAtPhaseEnd, regionalRevision, regionalContinuation, Optional.empty());
        }

        public Command(Revision execution, long sequence, CommandKind kind, Observation before,
                       MovementPhase phase, double begin, double end, boolean phaseFinal,
                       boolean releasesAtPhaseEnd, Optional<Revision> regionalRevision) {
            this(execution, sequence, kind, before, phase, begin, end, phaseFinal,
                 releasesAtPhaseEnd, regionalRevision, Optional.empty());
        }

        public Command(Revision execution, long sequence, CommandKind kind, Observation before,
                       MovementPhase phase, double begin, double end, boolean phaseFinal,
                       boolean releasesAtPhaseEnd) {
            this(execution, sequence, kind, before, phase, begin, end, phaseFinal,
                 releasesAtPhaseEnd, Optional.empty());
        }

        public boolean finalAdvance() { return phaseFinal && releasesAtPhaseEnd; }
    }
    public record
        Receipt(Revision execution, long sequence, Disposition disposition, Issue issue,
                Status movement, Optional<Observation> observation,
                Optional<Revision> regionalRevision, Optional<Revision> regionalContinuation,
                Optional<Revision> coordination, Optional<Revision> steeringBoundary) {
        public Receipt(Revision execution, long sequence, Disposition disposition, Issue issue,
                       Status movement, Optional<Observation> observation,
                       Optional<Revision> regionalRevision, Optional<Revision> regionalContinuation,
                       Optional<Revision> coordination) {
            this(execution, sequence, disposition, issue, movement, observation, regionalRevision,
                 regionalContinuation, coordination, Optional.empty());
        }

        public Receipt(Revision execution, long sequence, Disposition disposition, Issue issue,
                       Status movement, Optional<Observation> observation,
                       Optional<Revision> regionalRevision,
                       Optional<Revision> regionalContinuation) {
            this(execution, sequence, disposition, issue, movement, observation, regionalRevision,
                 regionalContinuation, Optional.empty());
        }

        public Receipt(Revision execution, long sequence, Disposition disposition, Issue issue,
                       Status movement, Optional<Observation> observation,
                       Optional<Revision> regionalRevision) {
            this(execution, sequence, disposition, issue, movement, observation, regionalRevision,
                 Optional.empty());
        }

        public Receipt(Revision execution, long sequence, Disposition disposition, Issue issue,
                       Status movement, Optional<Observation> observation) {
            this(execution, sequence, disposition, issue, movement, observation, Optional.empty());
        }
    }
    public record
        Report(Event event, Phase phase, Authority authority, Issue issue, Status movement,
               long work, long movementIndex, long pendingSequence, double elapsed,
               double movementElapsed, boolean interruptionRequested, Optional<Observation> arrival,
               Optional<NavigationRecovery.Report> recovery) {}
    public record Proposal(Report report, Optional<Command> command) {}
    public record
        CoordinatedProposal(Proposal proposal, long conversionWork, long conversionPeakBytes) {}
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

        public Status status() { return status; }
    }

    public record AvoidancePlane(Vec3 normal, double offset, double maximumResidual) {}
    public Report report();
    /** Snapshot of the last applied active phase. Keeping it does not renew this authority. */
    Optional<MovementEngagement> engagement(MovementEngagement.Limits limits);
    /** ABSENT until an applied interruption has settled the native authority. */
    public Optional<NavigationStop> stopped(NavigationStop.Limits limits);
    /** Available after the final receipt of an authorized partial hold. */
    public default Optional<NavigationStop> partialStop(NavigationStop.Limits limits) {
        return Optional.empty();
    }
    public Proposal propose(Observation current, double step);
    /**
     * Borrow a population for phase preparation. The self envelope must cover the
     * whole oriented phase relative to the body's reference point.
     */
    public Proposal proposeAvoiding(Observation current, double step, AvoidanceSnapshot snapshot,
                                    long selfIndex, boolean selfHullCoversPhase);
    /**
     * Borrow a population for phase preparation. The self envelope must cover the
     * whole oriented phase relative to the body's reference point.
     */
    public Proposal proposeAvoiding(Observation current, double step, AvoidanceSnapshot snapshot,
                                    long selfIndex, boolean selfHullCoversPhase,
                                    AvoidancePlane plane);
    /** Prepare one phase using applied peer programs. The host protects the permit before applying an effect. */
    public CoordinatedProposal proposeCoordinated(Observation current, double step,
                                                  AvoidanceSnapshot snapshot, long selfIndex,
                                                  boolean selfHullCoversPhase, AvoidancePlane plane,
                                                  Permit permit);
    /** Read the settled boundary. A newer observation may differ from the last receipt. */
    public Optional<RegionalFrontier> regionalFrontier();
    /** The confirmed stop and original destination, available after the window is released. */
    public Optional<RegionalStop> regionalStop();
    /** Reprepare the first incoming phase under the current authority and grant. */
    public Proposal proposeRegionalContinuation(Observation current, Revision renewedPermit);
    /** Prepare a staged coordinated transfer at the observed frontier. The host
     * verifies the peer proof and commits the regional and coordination permits
     * before applying the command. Pass a renewed regional permit for a deviated frontier. */
    public Proposal proposeCoordinatedRegionalContinuation(Observation current, Permit permit,
                                                           Optional<Revision> renewedPermit);
    /** Stage one successor. READY transfers its window and closes the consumed plan. */
    public Status stageRegional(NavigationPlan successor, Revision permit,
                                long maximumRegionalBytes);
    /** Stage a successor whose transfer requires a coordination permit. */
    public Status stageCoordinatedRegional(NavigationPlan successor, Revision regionalPermit,
                                           long maximumRegionalBytes);
    /** Payload retained by the current and staged windows under this authority. */
    public long regionalResidentBytes();
    /** The host supplies the actual observed outcome, including an explicit unknown outcome. */
    public Report acknowledge(Receipt result);
    public Report requestInterruption();
    /** Read a pending advance's references under a separate, explicit host grant. */
    public SampleResult samplePending(long sequence, Revision currentSource, long maximumWork);
}
