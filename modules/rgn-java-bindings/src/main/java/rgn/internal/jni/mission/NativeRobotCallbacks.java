// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.mission;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.motion.steering.BoundSteeringRegistry;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.jni.navigation.following.NativeFollowing;
import rgn.internal.jni.navigation.execution.ExecutionValues;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.mission.MissionAction.Order;
import rgn.mission.MissionCondition.Reading;
import rgn.mission.MissionInstance.Input;
import rgn.mission.MissionInstance;
import rgn.mission.RobotRegional;
import rgn.movement.Observation;
import rgn.mission.MissionStatus;
import rgn.mission.RobotHost;
import rgn.mission.RobotHost.Guide;
import rgn.mission.RobotHost.NavigationInput;
import rgn.mission.RobotJourney.Target;
import rgn.mission.RobotHost.PreparedPhase;
import rgn.motion.following.PathFollowing;
import rgn.support.Revision;

/** Synchronous typed projection of native Robot host queries. */
public final class NativeRobotCallbacks extends NativeCallback {
    private NativeRobotCallbacks() {}

    private record FollowingValue(Revision sequence, Revision permissions, Revision policy,
                                  List<Long> modelPhases, List<Long> fixedJunctions,
                                  Optional<PathFollowing.ProgramSource> programSource,
                                  Optional<NativeRegistry> registry,
                                  Optional<NativeFollowing.Source> source,
                                  Optional<PathFollowing.Guide> guide) {}
    private record FollowingInput(MissionStatus status, Optional<FollowingValue> following) {}

    private record GuideView(Revision guide, long phases, NativeQueryContext context)
        implements Guide {
        @Override public Revision revision() {
            context.token();
            return guide;
        }
        @Override public long phaseCount() {
            context.token();
            return phases;
        }
        @Override public Optional<PreparedPhase> phase(long index) {
            return phaseValue(context.token(), index).map(value ->
                new PreparedPhase(value.candidate(), value.begin(), value.end()));
        }
    }

    private static Reading read(MissionInstance.Observation observation, long predicate, Input input, long token) {
        return NativeMissionObservation.read(observation, predicate, input, token);
    }

    private static NavigationInput navigation(RobotHost host, Order action, long body, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(host.resolveNavigation(action, body, context));
        }
    }

    private static void request(RobotHost host, RobotRegional.Demand demand, long token) {
        try (var context = NativeQueryContext.open(token)) {
            host.requestRegion(demand, context);
        }
    }

    private static Revision permit(RobotHost host, RobotRegional.Handoff handoff, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return host.permitRegional(handoff, context)
                .filter(reply -> handoff.equals(reply.handoff()))
                .map(RobotRegional.Permit::identity).orElse(null);
        }
    }

    private static RobotRegional.Restart restart(RobotHost host, RobotRegional.RestartKey key,
                                                  Observation stopped, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return host.restartRegional(key, stopped, context)
                .filter(reply -> key.equals(reply.key())).orElse(null);
        }
    }

    private static FollowingInput following(RobotHost host, Order action, Revision revision,
                                            long phases, long token) {
        try (var context = NativeQueryContext.open(token)) {
            var input = Objects.requireNonNull(
                host.resolveFollowing(action, new GuideView(revision, phases, context), context));
            return new FollowingInput(input.status(), input.following().map(value ->
                new FollowingValue(value.sequence(), value.permissions(), value.policy(),
                                   value.modelPhases(), value.fixedJunctions(), value.programSource(),
                                   value.registry().map(BoundSteeringRegistry::borrowRegistry),
                                   Optional.empty(), Optional.empty())));
        }
    }

    private static NativeExecution.Receipt submit(Target target, NativeExecution.Command command,
                                                  NativeExecution.Samples samples, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return ExecutionValues.receipt(target.submit(ExecutionValues.command(command),
                Optional.ofNullable(samples).map(ExecutionValues::samples), context));
        }
    }

    private static NativeExecution.Receipt reconcile(Target target, Revision execution,
                                                     long sequence, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return ExecutionValues.receipt(target.reconcile(execution, sequence, context));
        }
    }
    private static native Optional<NativePlan.PreparedPhase> phaseValue(long token, long index);
}
