// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.context;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.movement.Observation;
import rgn.motion.following.OrientedFollowing;
import rgn.navigation.execution.NavigationStop;
import rgn.geometry.Vec3;
import rgn.movement.MovementValidator;
import rgn.movement.State;
import rgn.navigation.NavigationPlan;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.session.NavigationSession;
import rgn.support.Revision;

/** Fluent owner of the native AgentPlanRequest. Setters do not move an agent.
 * Repeated opens use independent grants/queries. JNI plans retain their captured inputs;
 * later setters and request closure never replace those snapshots or their authority. */
public interface AgentPlanRequest extends AutoCloseable {
    /** Logical input and aggregate JNI PMR caps; fixed controls, inherited and VM storage are separate. */
    record Limits(long maximumWireBytes, long maximumPlanBytes, long maximumSessionBytes) {
        /** Historical calls had no aggregate native PMR cap; component quotas still apply. */
        public Limits(long maximumWireBytes) {
            this(maximumWireBytes, Long.MAX_VALUE, Long.MAX_VALUE);
        }
        public Limits {
            if (maximumWireBytes < 0 || maximumPlanBytes < 0 || maximumSessionBytes < 0)
                throw new IllegalArgumentException("Negative request input/plan/session cap");
        }
    }
    /** World queries, not profile behavior. Following and snapshot pose are exclusive.
     * Callback services stay alive through dependent plans; they do not actuate an agent. */
    record World(Revision revision, Vec3 gravity, MovementValidator validator,
                 Optional<OrientedFollowing.Binding> following,
                 Optional<OrientedFollowing.PoseSampler> snapshotPose) {
        public World(Revision revision, Vec3 gravity, MovementValidator validator) {
            this(revision, gravity, validator, Optional.empty(), Optional.empty());
        }
        public World {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(gravity);
            Objects.requireNonNull(validator);
            Objects.requireNonNull(following);
            Objects.requireNonNull(snapshotPose);
            if (following.isPresent() && snapshotPose.isPresent())
                throw new IllegalArgumentException("Competing pose services in one world");
        }
    }
    record SessionRevisions(Revision source, Revision graph, Revision request) {
        public SessionRevisions {
            Objects.requireNonNull(source);
            Objects.requireNonNull(graph);
            Objects.requireNonNull(request);
        }
    }
    /** Copies the C++ snapshot; the source profile can then be closed.
     * Required world capabilities and frames are checked when opening, after all setters. */
    AgentPlanRequest usingProfile(NavigationProfile profile);
    AgentPlanRequest in(World world);
    AgentPlanRequest planning(World snapshot);
    /** Uses the initial domain captured by the context. */
    AgentPlanRequest from(State initial);
    /** Uses the terminal domain captured by the context. */
    AgentPlanRequest goal(State destination);
    /** Copies a state in the selected provider's frame. Availability is checked when opening. */
    AgentPlanRequest from(Domain domain, State initial);
    /** Copies a state in the selected provider's frame. Availability is checked when opening. */
    AgentPlanRequest goal(Domain domain, State destination);
    /** Copies the native proof/model; empty proof explicitly stages an invalid stop origin. */
    AgentPlanRequest afterStop(Optional<NavigationStop> proof, Observation observed,
                               Optional<NavigationStop.Connector> connector,
                               NavigationStop.SetupLimits limits);
    /** Continues towards the original goal recorded by MovementExecution.partialStop(). */
    AgentPlanRequest resume(Optional<NavigationStop> proof, Observation observed,
                            Optional<NavigationStop.Connector> connector,
                            NavigationStop.SetupLimits limits);
    /** Last native setup result; a Java preflight refusal leaves it unchanged. */
    Optional<NavigationStop.SetupReport> stopSetupReport();
    NavigationPlan open(Revision request, long maximumWork);
    /** Classifies a stable candidate list with the configured static profile and from() state.
     * Exclusive with goal(), planning() and afterStop(). Selection shares this work grant. */
    DestinationRanking rank(Revision request, List<DestinationRanking.Candidate> candidates,
                            long maximumWork);
    NavigationSession openSession(SessionRevisions revisions, long maximumWork);
    void close();
}
