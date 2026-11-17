// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.session;

import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.function.Supplier;
import rgn.internal.jni.motion.smoothing.SmoothingValues;
import rgn.internal.jni.motion.steering.BoundSteeringRegistry;
import rgn.internal.jni.navigation.context.RequestWorld;
import rgn.internal.jni.navigation.execution.BoundExecution;
import rgn.internal.jni.navigation.execution.ExecutionValues;
import rgn.internal.jni.navigation.following.NativeFollowing;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.search.NativeChanges;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.motion.following.OrientedFollowing.PoseSampler;
import rgn.motion.following.PathFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.SmoothingPass;
import rgn.motion.smoothing.SmoothingRegistry;
import rgn.movement.MovementPhase;
import rgn.movement.MovementValidator;
import rgn.movement.Observation;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.NavigationSourceComposition.PortCopy;
import rgn.navigation.context.NavigationSourceComposition.Statistics;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.MovementExecution.Proposal;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.SampleResult;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.ground.GroundSession;
import rgn.navigation.mixed.MixedSession;
import rgn.support.Revision;
import rgn.support.Status;

/** Complete public session view. Planning, grants and the only authority remain native. */
public class BoundSession implements NavigationSession {
    private final NativeSession peer;
    private final BoundExecution execution;
    private final RequestWorld live;
    private final boolean snapshotPose;
    private final long changedStates;
    private final boolean standalone;
    private Optional<NativePlan.Sequence> sequence = Optional.empty();
    private Throwable preparationFailure;
    private BoundSession(NativeSession peer, RequestWorld live, RequestWorld snapshot,
                         long changedStates, boolean standalone) {
        this.peer = peer;
        this.live = live;
        this.snapshotPose = snapshot.needsSnapshotPose();
        this.changedStates = changedStates;
        this.standalone = standalone;
        execution = BoundExecution.view(peer);
    }
    /** The supplied worlds are the actual instances captured by the request before opening. */
    public static BoundSession adopt(NativeSession peer, RequestWorld live, RequestWorld snapshot,
                                     long changedStates) {
        return adopt(peer, live, snapshot, changedStates, false);
    }
    public static BoundSession adopt(NativeSession peer, RequestWorld live, RequestWorld snapshot,
                                     long changedStates, boolean standalone) {
        checkAdoption(peer, live, snapshot, changedStates);
        return new BoundSession(peer, live, snapshot, changedStates, standalone);
    }
    private static void checkAdoption(NativeSession peer, RequestWorld live, RequestWorld snapshot,
                                      long changedStates) {
        Objects.requireNonNull(peer).checkOpen();
        Objects.requireNonNull(live);
        Objects.requireNonNull(snapshot);
        if (changedStates < 0)
            throw new IllegalArgumentException("Negative changed-state cap");
        if (peer.execution().execution().isPresent())
            throw new IllegalStateException("Adopt a session before admission");
    }
    private static final class Ground extends BoundSession implements GroundSession {
        Ground(NativeSession peer, RequestWorld live, RequestWorld snapshot, long changed,
               boolean standalone) {
            super(peer, live, snapshot, changed, standalone);
        }
    }
    private static final class Mixed extends BoundSession implements MixedSession {
        private final NativeSession nativePeer;
        Mixed(NativeSession peer, RequestWorld live, RequestWorld snapshot, long changed) {
            super(peer, live, snapshot, changed, false);
            nativePeer = peer;
        }
        @Override
        public Ports ports() {
            return call(nativePeer::mixedPorts);
        }
    }
    public static GroundSession adoptGround(NativeSession peer, RequestWorld live,
                                            RequestWorld snapshot, long changed,
                                            boolean standalone) {
        checkAdoption(peer, live, snapshot, changed);
        return new Ground(peer, live, snapshot, changed, standalone);
    }
    public static MixedSession adoptMixed(NativeSession peer, RequestWorld live,
                                          RequestWorld snapshot, long changed) {
        checkAdoption(peer, live, snapshot, changed);
        peer.mixedPorts();
        return new Mixed(peer, live, snapshot, changed);
    }
    public static NativeSession nativeValue(NavigationSession value) {
        if (!(Objects.requireNonNull(value) instanceof BoundSession session))
            throw new IllegalArgumentException("An RGN JNI navigation session is required");
        session.peer.checkOpen();
        return session.peer;
    }
    final <T> T call(Supplier<T> operation) {
        if (NativeRawQuery.ownerCallActive())
            throw new PlanningException(new NavigationPlan.Report(Status.REENTRANT, 0, 0, 0, 0),
                                        null);
        try {
            return operation.get();
        } catch (WrongThreadException failure) {
            if (standalone)
                throw failure;
            throw new PlanningException(new NavigationPlan.Report(Status.WRONG_THREAD, 0, 0, 0, 0),
                                        failure);
        }
    }
    private Report facts(NativeSession.Report report) { return facts(report, report.status()); }
    private Report facts(NativeSession.Report report, Status status) {
        var v = report.snapshot().orElseThrow(
            () -> new LinkageError("Missing native session snapshot"));
        var current = peer.sequence();
        if (current.isPresent() || v.phase() != NativeSession.Phase.READY)
            sequence = current;
        var plan = new NavigationPlan.Report(
            status, report.work(), sequence.map(NativePlan.Sequence::phases).orElse(0L),
            sequence.map(NativePlan.Sequence::cost).orElse(0.0),
            sequence.map(NativePlan.Sequence::duration).orElse(0.0));
        return new Report(plan, v.source(), v.search().graph(), v.search().search().revision(),
                          v.snapshotWorld(), v.liveWorld(), v.search().episode(),
                          v.search().totalWork());
    }
    private Report checked(NativeSession.Report report) {
        var result = facts(report);
        if (report.failure().isPresent())
            throw new PlanningException(result.plan(), report.failure().orElseThrow());
        return result;
    }
    @Override
    public Report report() {
        return call(() -> checked(peer.report()));
    }
    @Override
    public Report advance(long maximumSteps) {
        return call(() -> {
            var value = peer.advance(maximumSteps);
            if (value.snapshot().map(NativeSession.Snapshot::phase).orElse(null) ==
                NativeSession.Phase.FAILED) {
                // One reference per planning episode. A native mutation retires
                // the episode on commit. Host throwable storage remains separate.
                if (preparationFailure == null)
                    preparationFailure = value.failure().orElse(null);
                if (preparationFailure != null)
                    throw new PlanningException(facts(value, Status.CALLBACK_FAILURE).plan(),
                                                preparationFailure);
            }
            return checked(value);
        });
    }
    @Override
    public Report cancel() {
        return call(() -> {
            var report = peer.cancel();
            preparationFailure = null;
            return checked(report);
        });
    }
    @Override
    public Optional<Statistics> sourceComposition() {
        return call(() -> {
            var report = peer.report();
            checked(report);
            return report.snapshot().orElseThrow().composition();
        });
    }
    @Override
    public PortCopy copySourcePorts(long[] ids, long maximumWireBytes) {
        Objects.requireNonNull(ids);
        if (maximumWireBytes < 0)
            throw new IllegalArgumentException("Negative port cap");
        return call(() -> {
            var report = peer.report();
            var facts = checked(report);
            long count =
                report.snapshot().orElseThrow().composition().map(Statistics::ports).orElse(0L);
            long bytes = Math.min(maximumWireBytes, (long)ids.length * Long.BYTES);
            if (count > bytes / Long.BYTES)
                return new PortCopy(Status.MEMORY_LIMIT, facts.source(), count);
            var copied = peer.ports(count, bytes);
            if (copied.status() == Status.READY) {
                if (copied.ids().length != count)
                    throw new LinkageError("Native port count changed");
                System.arraycopy(copied.ids(), 0, ids, 0, copied.ids().length);
            }
            return new PortCopy(copied.status(), facts.source(), count);
        });
    }
    @Override
    public Optional<CanonicalRange> canonicalRange() {
        return call(() -> {
            var report = peer.report();
            checked(report);
            var v = report.snapshot().orElseThrow();
            return v.canonicalStates().isPresent()
                ? Optional.of(new CanonicalRange(v.source(), v.canonicalStates().getAsLong()))
                : Optional.empty();
        });
    }
    @Override
    public Optional<MovementPhase> phase(long index) {
        return call(() -> peer.phase(index).map(v -> v.candidate().phase()));
    }
    @Override
    public Optional<SmoothingRevision> smoothingRevision() {
        return call(() -> {
            var v = checked(peer.report());
            return peer.sequence().map(s -> new SmoothingRevision(s.revision(), v.episode()));
        });
    }
    private PlanSmoothing.Report smooth(long episode, Supplier<PlanSmoothing.Report> operation) {
        return call(() -> {
            if (checked(peer.report()).episode() != episode)
                return new PlanSmoothing.Report(Status.STALE, false, false, 0, 0, 0, 0, 0);
            return operation.get();
        });
    }
    @Override
    public PlanSmoothing.Report smooth(long episode, PlanSmoothing.Input input) {
        return smooth(episode, () -> SmoothingValues.report(peer.smooth(input)));
    }
    @Override
    public PlanSmoothing.Report smooth(long episode, PlanSmoothing.Input input,
                                       SmoothingPass.Strategy host) {
        Objects.requireNonNull(host);
        return smooth(episode,
                      ()
                          -> standalone ? SmoothingValues.standalone(
                                              host, strategy -> peer.smooth(input, strategy))
                                        : SmoothingValues.report(peer.smooth(input, host)));
    }
    @Override
    public PlanSmoothing.Report smoothWithRegistry(long episode, PlanSmoothing.Input input,
                                                   SmoothingRegistry registry) {
        Objects.requireNonNull(registry);
        return smooth(episode, () -> SmoothingValues.report(peer.smooth(registry, input)));
    }
    @Override
    public Status publishWorld(Revision revision) {
        return call(() -> {
            peer.checkOpen();
            return live.publish(revision);
        });
    }
    private static boolean valid(Revision revision) {
        return revision != null && revision.identity() != 0 && revision.revision() != 0;
    }
    private Repair refused(Status status, Disposition disposition, long work) {
        return new Repair(status, disposition, false, work, checked(peer.report()),
                          Optional.empty());
    }
    @Override
    public Repair repair(Change change, long[] ids, MovementValidator validator) {
        return repair(change, OptionalLong.empty(), ids, validator, null);
    }
    @Override
    public Repair repair(Change change, long initial, long[] ids, MovementValidator validator) {
        return repair(change, OptionalLong.of(initial), ids, validator, null);
    }
    @Override
    public Repair repair(Change change, long[] ids, MovementValidator validator, PoseSampler pose) {
        return repair(change, OptionalLong.empty(), ids, validator, Objects.requireNonNull(pose));
    }
    @Override
    public Repair repair(Change change, long initial, long[] ids, MovementValidator validator,
                         PoseSampler pose) {
        return repair(change, OptionalLong.of(initial), ids, validator,
                      Objects.requireNonNull(pose));
    }
    private Repair repair(Change change, OptionalLong initial, long[] ids,
                          MovementValidator validator, PoseSampler pose) {
        Objects.requireNonNull(change);
        Objects.requireNonNull(ids);
        Objects.requireNonNull(validator);
        return call(() -> {
            var current = checked(peer.report());
            if (!valid(change.source()) || !valid(change.fromGraph()) || !valid(change.toGraph()) ||
                !valid(change.request()) || !valid(change.world()))
                return refused(Status.INVALID, Disposition.INVALID, 0);
            if (!change.source().equals(current.source()))
                return refused(Status.UNSUPPORTED, Disposition.RESTART_REQUIRED, 0);
            if (!change.fromGraph().equals(current.graph()) ||
                change.world().identity() != current.snapshotWorld().identity() ||
                Long.compareUnsigned(change.world().revision(),
                                     current.snapshotWorld().revision()) < 0)
                return refused(Status.STALE, Disposition.INVALID, 0);
            if (snapshotPose != (pose != null))
                return refused(snapshotPose ? Status.UNSUPPORTED : Status.INVALID,
                               Disposition.INVALID, 0);
            var controls = NativeChanges.controls();
            if (ids.length > changedStates ||
                ids.length > change.inputBytes() / controls.stateBytes())
                return refused(Status.MEMORY_LIMIT, Disposition.REFUSED, 0);
            long staging = (long)ids.length * controls.stateBytes();
            // N IDs: O(N) conversion plus native sort/dedup; staging and retained
            // batch share inputBytes. The consumed prefix stays in the accepted
            // native grant. Host/VM/control allocations are separate.
            var batch = NativeChanges.create(
                change.fromGraph(), change.toGraph(), ids,
                new NativeChanges.Limits(changedStates, staging, change.inputBytes() - staging,
                                         change.work(), controls.peerBytes()));
            if (batch.changes().isEmpty())
                return refused(batch.report().status(), Disposition.REFUSED, batch.report().work());
            try (var changes = batch.changes().orElseThrow()) {
                return mutation(
                    peer.update(live.snapshot(change.world(), validator, pose), changes,
                                change.request(), initial,
                                new NativeSession.MutationLimits(
                                    change.work(), NativeSession.controls().updateBytes(),
                                    batch.report().work())),
                    batch.report().work());
            }
        });
    }
    private Repair mutation(NativeSession.Mutation result) { return mutation(result, 0); }
    private Repair mutation(NativeSession.Mutation result, long prefix) {
        if (result.committed()) {
            sequence = Optional.empty();
            preparationFailure = result.current().status() == Status.CALLBACK_FAILURE
                                     ? result.current().failure().orElse(null)
                                     : null;
        }
        var disposition = switch (result.disposition()) {
            case ACCEPTED -> Disposition.ACCEPTED;
            case BUSY -> Disposition.BUSY;
            case TERMINAL -> Disposition.TERMINAL;
            case INVALID_UPDATE -> Disposition.INVALID;
            case REQUIRES_RESTART -> Disposition.RESTART_REQUIRED;
            case REFUSED -> Disposition.REFUSED;
        };
        return new Repair(result.status(), disposition, result.committed(), prefix + result.work(),
                          facts(result.current()), result.current().failure());
    }
    @Override
    public PathCopy copyPath(long[] states, long maximumBytes) {
        return copyPath(Objects.requireNonNull(states), null, maximumBytes);
    }
    @Override
    public PathCopy copyPathSteps(PathStep[] steps, long maximumBytes) {
        return copyPath(null, Objects.requireNonNull(steps), maximumBytes);
    }
    private PathCopy copyPath(long[] states, PathStep[] steps, long maximumBytes) {
        if (maximumBytes < 0)
            throw new IllegalArgumentException("Negative path cap");
        return call(() -> {
            int count = states != null ? states.length : steps.length;
            long stride = states != null ? Long.BYTES : NativeSession.pathStepBytes();
            long transfer = (long)count * stride;
            var copied = peer.path(transfer <= maximumBytes ? count : 0,
                                   transfer <= maximumBytes ? maximumBytes - transfer : 0);
            var facts = checked(copied.report());
            if (copied.status() == Status.READY) {
                if (copied.steps().size() != copied.requiredSteps() ||
                    copied.steps().size() > count)
                    throw new LinkageError("Invalid native path length");
                // O(P) output writes after the complete native copy succeeds;
                // refusals leave caller arrays unchanged. No second path retained.
                for (int i = 0; i < copied.steps().size(); ++i) {
                    if (states != null)
                        states[i] = copied.steps().get(i).state();
                    else
                        steps[i] = copied.steps().get(i);
                }
            }
            return new PathCopy(copied.status(), facts.source(), facts.graph(), facts.request(),
                                copied.requiredSteps());
        });
    }
    private boolean matches(Departure departure, Report current) {
        return departure.source().equals(current.source()) &&
            departure.graph().equals(current.graph()) &&
            departure.fromRequest().equals(current.request());
    }
    @Override
    public Repair reanchor(Departure departure) {
        Objects.requireNonNull(departure);
        return call(() -> {
            var current = checked(peer.report());
            if (!valid(departure.request()))
                return refused(Status.INVALID, Disposition.INVALID, 0);
            if (!matches(departure, current))
                return refused(Status.STALE, Disposition.INVALID, 0);
            return mutation(
                peer.reanchor(departure.initial(), departure.request(),
                              new NativeSession.MutationLimits(
                                  departure.work(), NativeSession.controls().reanchorBytes())));
        });
    }
    @Override
    public Repair reanchorFromStop(StoppedDeparture input) {
        Objects.requireNonNull(input);
        Objects.requireNonNull(input.departure());
        return call(() -> {
            var departure = input.departure();
            var current = checked(peer.report());
            if (!valid(departure.request()))
                return refused(Status.INVALID, Disposition.INVALID, 0);
            if (!matches(departure, current))
                return refused(Status.STALE, Disposition.INVALID, 0);
            return mutation(peer.reanchorFromStop(
                new NativeSession.StoppedDeparture(input.observation(), departure.initial(),
                                                   input.connector()),
                departure.request(),
                new NativeSession.MutationLimits(departure.work(),
                                                 NativeSession.controls().reanchorBytes())));
        });
    }
    @Override
    public Admission admit(Revision identity, long maximumWork) {
        return call(() -> {
            checked(peer.report());
            var result =
                peer.admit(identity, new NativeSession.MutationLimits(
                                         maximumWork, NativeSession.controls().admissionBytes()));
            return new Admission(result.status(), result.committed(),
                                 result.execution().map(ExecutionValues::report), result.failure());
        });
    }
    @Override
    public Optional<PathFollowing.Guide> followingGuide() {
        return call(peer::followingGuide);
    }
    @Override
    public PathFollowing.Admission follow(PathFollowing.Request request) {
        Objects.requireNonNull(request);
        return call(() -> {
            checked(peer.report());
            var input = new NativeFollowing.Input(request.permissions(), request.policy(),
                                                  request.programSource());
            var limits = new NativeFollowing.Limits(
                request.work(), request.maximumPermissionBytes(),
                NativeSession.controls().admissionBytes(), request.maximumWireBytes());
            var result = request.registry().isPresent()
                             ? peer.follow(BoundSteeringRegistry.nativeValue(
                                               request.registry().orElseThrow()),
                                           request.execution(), input, limits)
                             : peer.follow(request.execution(), input, limits);
            return ExecutionValues.following(result, execution);
        });
    }
    @Override
    public MovementExecution execution() {
        return call(() -> {
            peer.checkOpen();
            return execution;
        });
    }
    @Override
    public Proposal propose(Observation observation, double step) {
        try {
            return execution.propose(observation, step);
        } catch (ExecutionException failure) {
            // The session's proposal API reports an unadmitted slot as INVALID.
            if (failure.status() == Status.ABSENT)
                throw new ExecutionException(Status.INVALID, failure.getCause());
            throw failure;
        }
    }
    @Override
    public MovementExecution.Report acknowledge(Receipt receipt) {
        return execution.acknowledge(receipt);
    }
    @Override
    public MovementExecution.Report requestInterruption() {
        return execution.requestInterruption();
    }
    @Override
    public SampleResult samplePending(long sequence, Revision source, long maximumWork) {
        return execution.samplePending(sequence, source, maximumWork);
    }
    @Override
    public void close() {
        call(() -> {
            peer.close();
            preparationFailure = null;
            return null;
        });
    }
}
