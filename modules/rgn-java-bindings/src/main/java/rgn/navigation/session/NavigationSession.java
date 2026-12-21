// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.session;

import java.util.Optional;
import java.util.OptionalLong;
import rgn.motion.following.OrientedFollowing.PoseSampler;
import rgn.motion.following.PathFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.SmoothingPass;
import rgn.motion.smoothing.SmoothingRegistry;
import rgn.movement.MovementPhase;
import rgn.movement.MovementValidator;
import rgn.movement.Observation;
import rgn.navigation.NavigationFrame;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution.Proposal;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.SampleResult;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;
import rgn.navigation.context.NavigationSourceComposition.Statistics;
import rgn.navigation.context.NavigationSourceComposition.PortCopy;
import rgn.support.Status;

/** Owner-thread planning repair and observed execution; one existing movement authority. */
public interface NavigationSession extends AutoCloseable {
    public record
        PathCopy(Status status, Revision source, Revision graph, Revision request, long states) {}

    /** Dense IDs in [0, states), qualified by the immutable source. */
    public record CanonicalRange(Revision source, long states) {}

    /** The incoming action is absent at the path root. */
    public record PathStep(long state, OptionalLong action) {}

    /** The sequence and its repair episode form one permission boundary. */
    public record SmoothingRevision(Revision sequence, long episode) {}

    public record Departure(Revision source, Revision graph, Revision fromRequest, Revision request,
        long initial, long work) {
        public Departure {
            if (work < 0) {
                throw new IllegalArgumentException("Negative departure work grant");
            }
        }
    }

    public record
        StoppedDeparture(Departure departure, Observation observation, OptionalLong connector) {}

    public record Change(Revision source, Revision fromGraph, Revision toGraph, Revision request,
        Revision world, long work, long inputBytes) {
        public Change {
            if (work < 0 || inputBytes < 0) {
                throw new IllegalArgumentException("Repair limits must be nonnegative");
            }
        }
    }

    public record
        Report(NavigationPlan.Report plan, Revision source, Revision graph, Revision request,
            Revision snapshotWorld, Revision liveWorld, long episode, long totalSearchWork) {}

    public enum Disposition { ACCEPTED, BUSY, TERMINAL, INVALID, RESTART_REQUIRED, REFUSED }

    public record Repair(Status status, Disposition disposition, boolean committed, long work,
        Report session, Optional<Throwable> callbackFailure) {}

    public record Admission(Status status, boolean committed,
        Optional<MovementExecution.Report> execution, Optional<Throwable> callbackFailure) {}

    /** Empty for sources outside native composition. Counters describe opening only. */
    public Optional<Statistics> sourceComposition();
    /** Copy active port IDs in declaration order. Refusal writes no IDs and never retries. */
    public PortCopy copySourcePorts(long[] ids, long maximumWireBytes);

    public Report report();

    public Report advance(long maximumSteps);
    /** Advance until the native time or step limit, retaining this owner's grant. */
    default NavigationFrame.Result<Report> advanceFrame(NavigationFrame.Limits limits) {
        throw new UnsupportedOperationException("Timed navigation is unavailable on this owner");
    }

    /** Cancel planning and discard its proposal. Any admitted authority still settles receipts. */
    public Report cancel();

    /** Read the exact range if the source declares one. This does not consume planning work. */
    public Optional<CanonicalRange> canonicalRange();

    public Optional<MovementPhase> phase(long index);

    public Optional<SmoothingRevision> smoothingRevision();

    /** Smooth the future proposal under its exact episode and sequence. */
    public PlanSmoothing.Report smooth(long episode, PlanSmoothing.Input input);

    /** Bind the configured HOST pass to the future proposal for this transaction. */
    public PlanSmoothing.Report smooth(
        long episode, PlanSmoothing.Input input, SmoothingPass.Strategy strategy);

    /** Registry is borrowed only for this operation under the exact episode. */
    public PlanSmoothing.Report smoothWithRegistry(long episode, PlanSmoothing.Input input, SmoothingRegistry registry);

    /** Publish the revision already observed by the live validator. */
    public Status publishWorld(Revision world);

    /** Borrow the complete list of affected canonical IDs for this call. */
    public Repair repair(Change change, long[] ids, MovementValidator validator);

    /** Adopt the changed graph and a canonical departure from its source in one episode. */
    public Repair repair(Change change, long initial, long[] ids, MovementValidator validator);

    /** Adopt the validator and pose sampler together for the new immutable planning snapshot. */
    public Repair repair(Change change, long[] ids, MovementValidator validator, PoseSampler pose);

    /** Adopt the new snapshot and canonical departure in the same repair. */
    public Repair repair(
        Change change, long initial, long[] ids, MovementValidator validator, PoseSampler pose);

    /**
     * Copy the complete canonical path under the current planning grant. The byte limit
     * covers Java transfer and native scratch. The supplied array is untouched on refusal.
     */
    public PathCopy copyPath(long[] states, long maximumBytes);

    /**
     * Copy IDs and incoming actions under the same planning grant and transfer limit.
     * The limit covers wire storage and native scratch. The resulting Java records
     * belong to the caller and are bounded by the supplied array length.
     */
    public PathCopy copyPathSteps(PathStep[] steps, long maximumBytes);

    /** Select a canonical departure on the same graph under a new planning grant. */
    public Repair reanchor(Departure departure);

    /**
     * Prepare a new episode from a confirmed, unowned stop.
     * A newer world revision requires a fresh sample of the exact stopped
     * state and an incident action for validating the connector.
     */
    public Repair reanchorFromStop(StoppedDeparture departure);

    public Admission admit(Revision identity, long maximumWork);

    public Optional<PathFollowing.Guide> followingGuide();

    public PathFollowing.Admission follow(PathFollowing.Request request);

    public Proposal propose(Observation observation, double step);

    /** Reuse the session's execution facade after a successful admission. */
    public MovementExecution execution();

    public MovementExecution.Report acknowledge(Receipt receipt);

    public MovementExecution.Report requestInterruption();

    public SampleResult samplePending(long sequence, Revision currentSource, long maximumWork);

    public void close();
}
