// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.mission;

import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import rgn.internal.jni.mission.NativeRobotBuilder;
import rgn.mission.MissionAction.Id;
import rgn.mission.MissionAction.Order;
import rgn.mission.MissionAction.Phase;
import rgn.mission.MissionAction.Resource;
import rgn.mission.MissionAction.Ticket;
import rgn.mission.MissionAction.Wait;
import rgn.mission.MissionInstance.PostStatus;
import rgn.mission.MissionInstance.Step;
import rgn.mission.StateMachine.StateId;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.movement.Observation;
import rgn.navigation.NavigationFrame;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.NavigationSourceComposition.Statistics;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.AvoidancePlane;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.Proposal;
import rgn.navigation.execution.NavigationStop;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.search.SearchRegistry;
import rgn.support.Revision;
import rgn.support.Status;

/** Confined mission with the native navigation session as sole movement authority. */
public interface Robot extends AutoCloseable {
    record Limits(MissionInstance.Limits mission, long maximumBytes, long maximumNavigationActions,
                  long maximumHostScratchBytes, long planningCredits, long executionCredits,
                  long planningStepsPerPoll, long maximumInputBytes, long maximumTransportBytes,
                  OptionalLong maximumPlanningNanosPerPoll) {
        public Limits(MissionInstance.Limits mission, long maximumBytes, long maximumNavigationActions,
                      long maximumHostScratchBytes, long planningCredits, long executionCredits,
                      long planningStepsPerPoll, long maximumInputBytes, long maximumTransportBytes) {
            this(mission, maximumBytes, maximumNavigationActions, maximumHostScratchBytes,
                 planningCredits, executionCredits, planningStepsPerPoll, maximumInputBytes,
                 maximumTransportBytes, OptionalLong.empty());
        }
        public Limits {
            Objects.requireNonNull(mission);
            if (maximumPlanningNanosPerPoll.isPresent() && maximumPlanningNanosPerPoll.getAsLong() <= 0)
                throw new IllegalArgumentException("Robot planning duration must be positive");
            if (maximumBytes < 0 || maximumNavigationActions < 0 || maximumHostScratchBytes < 0 ||
                planningCredits < 0 || executionCredits < 0 || planningStepsPerPoll < 0 ||
                maximumInputBytes < 0 || maximumTransportBytes < 0)
                throw new IllegalArgumentException("Negative Robot quota");
        }
    }

    record Open(MissionStatus status, Optional<Robot> robot, Optional<Throwable> cause) {}
    record ActionPoll(MissionStatus status, Phase phase, Wait reason, Optional<Order> order,
                      Status navigation, Optional<Throwable> cause) {}
    record PlanningMemory(long peakPathBytes, long peakAssemblyBytes, long sourceResidentBytes,
                          long sourcePeakBytes, long sourceControlBytes, long graphControlBytes,
                          long controlBytes, long peakUpdateBytes) {}
    record Preparation(long work, long phases, long peakScratchBytes, long residentBytes,
                       long peakRetainedBytes, long controlBytes) {}
    record Planning(Status status, RobotHost.Revisions revisions, long initial, long terminal,
                    long episode, long searchWork, long planningWork, Preparation preparation,
                    PlanningMemory memory, Optional<Statistics> composition,
                    OptionalLong canonicalStateCount, OptionalDouble stopConnectorCost) {}
    record Navigation(Ticket ticket, Optional<Planning> planning,
                      Optional<MovementExecution.Report> execution, Optional<Revision> configuration,
                      boolean stopping, boolean awaitingMissionReceipt,
                      Optional<RobotRegional.Progress> regional, Optional<NavigationFrame> frame) {
        public Navigation(Ticket ticket, Optional<Planning> planning,
                          Optional<MovementExecution.Report> execution, Optional<Revision> configuration,
                          boolean stopping, boolean awaitingMissionReceipt,
                          Optional<RobotRegional.Progress> regional) {
            this(ticket, planning, execution, configuration, stopping, awaitingMissionReceipt,
                 regional, Optional.empty());
        }
        public Navigation(Ticket ticket, Optional<Planning> planning,
                          Optional<MovementExecution.Report> execution, Optional<Revision> configuration,
                          boolean stopping, boolean awaitingMissionReceipt) {
            this(ticket, planning, execution, configuration, stopping, awaitingMissionReceipt, Optional.empty());
        }
    }

    record Avoidance(AvoidanceSnapshot population, long selfIndex, boolean selfHullCoversPhase,
                     Optional<AvoidancePlane> plane, long maximumInputBytes) {
        public Avoidance {
            Objects.requireNonNull(population);
            Objects.requireNonNull(plane);
            if (selfIndex < 0 || maximumInputBytes < 0)
                throw new IllegalArgumentException("Negative avoidance index or quota");
        }
    }
    record MovementProposal(MissionStatus status, Optional<Proposal> proposal,
                            Optional<Throwable> cause) {}
    record MovementUpdate(MissionStatus status, Optional<MovementExecution.Report> report,
                          Optional<Throwable> cause) {}

    static Builder builder(long owner, long body) {
        return new NativeRobotBuilder(owner, body);
    }

    interface Builder {
        Builder mission(StateMachine mission);
        Builder usingProfile(NavigationProfile profile);
        Builder in(NavigationContext context);
        Builder regional();
        Builder regional(SearchRegistry searches);
        Builder host(RobotHost host);
        Builder navigationActions(Resource movement, Id... actions);
        Open open(Limits limits, long work, long startNanos);
        /** Opens a fresh isolated journey. No physical target or command escapes. */
        RobotTrace.Report replayTo(MissionValue destination, RobotJourney.Limits limits,
                                   long work, long startNanos, RobotTrace.Replay input);
        RobotJourney.Open navigateTo(MissionValue destination, RobotJourney.Limits limits,
                                     long work, long startNanos,
                                     Optional<RobotJourney.Actuation> actuation);
        default RobotJourney.Open navigateTo(MissionValue destination, RobotJourney.Limits limits,
                                             long work, long startNanos) {
            return navigateTo(destination, limits, work, startNanos, Optional.empty());
        }
    }

    StateId state();
    PostStatus post(MissionEvent event, long work);
    MissionFact.Reading fact(MissionFact.Id id, long work);
    MissionStatus setFact(MissionFact.Write write, long work);
    Step advance(long timeNanos, long work);
    ActionPoll nextAction(long work);
    MissionStatus receiveAction(MissionAction.Receipt receipt, long work);
    MissionStatus cancelAction(long work);
    MissionStatus resumeAction(long work);
    Optional<Navigation> navigation();
    Optional<NavigationStop> stopped(NavigationStop.Limits limits);
    Optional<Command> pendingMovement();
    /** Sample the original pending advance using an explicit host grant. */
    MovementExecution.SampleResult samplePending(long sequence, Revision source, long work,
                                                  long maximumScratchBytes);
    MovementProposal proposeMovement(Observation observation, double step, long work,
                                     Optional<Avoidance> avoidance);
    default MovementProposal proposeMovement(Observation observation, double step, long work) {
        return proposeMovement(observation, step, work, Optional.empty());
    }
    MovementUpdate receiveMovement(MovementExecution.Receipt receipt, long work);
    /** Close after settling the physical authority and outstanding action receipts. */
    @Override void close();
}
