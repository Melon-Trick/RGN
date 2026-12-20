// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.mission;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.mission.MissionAction.Order;
import rgn.motion.following.PathFollowing.ProgramSource;
import rgn.motion.steering.SteeringRegistry;
import rgn.movement.MovementWorld;
import rgn.movement.MovementModel.Candidate;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.execution.NavigationStop;
import rgn.support.QueryContext;
import rgn.support.Revision;

/** Bounded observations and input resolution for a single native Robot owner. */
public interface RobotHost extends MissionInstance.Observation {
    record Endpoint(State state, Optional<Domain> domain) {
        public Endpoint {
            Objects.requireNonNull(state);
            Objects.requireNonNull(domain);
        }
    }

    record Revisions(Revision source, Revision graph, Revision request) {
        public Revisions {
            Objects.requireNonNull(source);
            Objects.requireNonNull(graph);
            Objects.requireNonNull(request);
        }
    }

    record StoppedStart(NavigationStop proof, Optional<NavigationStop.Connector> connector,
                        long maximumConnectorKeyBytes) {
        public StoppedStart {
            Objects.requireNonNull(proof);
            Objects.requireNonNull(connector);
            if (maximumConnectorKeyBytes < 0)
                throw new IllegalArgumentException("Negative stop connector key limit");
        }
    }

    record Route(MovementWorld world, MovementWorld snapshot, Observation observation,
                 Endpoint initial, Endpoint goal, Revisions revisions, long executionIdentity,
                 Optional<StoppedStart> stopped, Optional<RobotRegional.Route> regional) {
        public Route(MovementWorld world, MovementWorld snapshot, Observation observation,
                     Endpoint initial, Endpoint goal, Revisions revisions, long executionIdentity,
                     Optional<StoppedStart> stopped) {
            this(world, snapshot, observation, initial, goal, revisions, executionIdentity,
                 stopped, Optional.empty());
        }

        public static Route regional(MovementWorld world, Observation observation, State goal,
                                     Revisions revisions, long executionIdentity,
                                     RobotRegional.Route route) {
            return new Route(world, world, observation, new Endpoint(observation.state(), Optional.empty()),
                             new Endpoint(goal, Optional.empty()), revisions, executionIdentity,
                             Optional.empty(), Optional.of(route));
        }

        public Route {
            Objects.requireNonNull(world);
            Objects.requireNonNull(snapshot);
            Objects.requireNonNull(observation);
            Objects.requireNonNull(initial);
            Objects.requireNonNull(goal);
            Objects.requireNonNull(revisions);
            Objects.requireNonNull(stopped);
            Objects.requireNonNull(regional);
        }
    }

    record NavigationInput(MissionStatus status, Optional<Route> route) {
        public NavigationInput {
            Objects.requireNonNull(status);
            Objects.requireNonNull(route);
            if ((status == MissionStatus.READY) != route.isPresent())
                throw new IllegalArgumentException("Navigation status and route disagree");
        }
        public static NavigationInput ready(Route route) {
            return new NavigationInput(MissionStatus.READY, Optional.of(route));
        }
        public static NavigationInput unavailable(MissionStatus status) {
            return new NavigationInput(status, Optional.empty());
        }
    }

    record PreparedPhase(Candidate movement, double begin, double end) {}
    /** Callback-local view over the immutable prepared phases. */
    interface Guide {
        Revision revision();
        long phaseCount();
        Optional<PreparedPhase> phase(long index);
    }
    /** Permissions reference the exact prepared sequence and remain stable through the callback. */
    record Following(Revision sequence, Revision permissions, Revision policy,
                     List<Long> modelPhases, List<Long> fixedJunctions,
                     Optional<ProgramSource> programSource, Optional<SteeringRegistry> registry) {
        public Following {
            Objects.requireNonNull(sequence);
            Objects.requireNonNull(permissions);
            Objects.requireNonNull(policy);
            Objects.requireNonNull(modelPhases);
            Objects.requireNonNull(fixedJunctions);
            Objects.requireNonNull(programSource);
            Objects.requireNonNull(registry);
        }
    }

    record FollowingInput(MissionStatus status, Optional<Following> following) {
        public FollowingInput {
            Objects.requireNonNull(status);
            Objects.requireNonNull(following);
            if (status != MissionStatus.READY && following.isPresent())
                throw new IllegalArgumentException("Following status and policy disagree");
        }
        public static FollowingInput ordinaryAdmission() {
            return new FollowingInput(MissionStatus.READY, Optional.empty());
        }
    }

    NavigationInput resolveNavigation(Order order, long body, QueryContext context);
    default void requestRegion(RobotRegional.Demand demand, QueryContext context) {}
    default Optional<RobotRegional.Permit> permitRegional(RobotRegional.Handoff handoff,
                                                          QueryContext context) {
        return Optional.empty();
    }
    default Optional<RobotRegional.Restart> restartRegional(RobotRegional.RestartKey key,
                                                            Observation stopped,
                                                            QueryContext context) {
        return Optional.empty();
    }
    default FollowingInput resolveFollowing(Order order, Guide sequence, QueryContext context) {
        return FollowingInput.ordinaryAdmission();
    }
}
