// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.session;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnRepairReport;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSessionAdmissionReport;
import rgn.internal.ffm.RgnSessionCanonicalRange;
import rgn.internal.ffm.RgnSessionPath;
import rgn.internal.ffm.RgnSessionPathStep;
import rgn.internal.ffm.RgnSessionReport;
import rgn.internal.ffm.RgnSessionSmoothingRevision;
import rgn.internal.ffm.RgnSnapshotPoseHost;
import rgn.internal.runtime.navigation.NativeExecution;
import rgn.internal.runtime.navigation.NativePlan;
import rgn.internal.runtime.navigation.PlanAccess;
import rgn.internal.runtime.search.NavigationRegistryBindings;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.context.SourceCompositionWire;
import rgn.navigation.context.NavigationSourceComposition.Statistics;
import rgn.navigation.context.NavigationSourceComposition.PortCopy;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.following.FollowingWire;
import rgn.internal.transport.following.OrientedFollowingWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.session.SessionWire;
import rgn.motion.following.OrientedFollowing.PoseSampler;
import rgn.motion.following.PathFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.SmoothingPass;
import rgn.motion.smoothing.SmoothingRegistry;
import rgn.movement.MovementPhase;
import rgn.movement.MovementValidator;
import rgn.movement.Observation;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution.Proposal;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.SampleResult;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.session.NavigationSession.Admission;
import rgn.navigation.session.NavigationSession.Change;
import rgn.navigation.session.NavigationSession.Disposition;
import rgn.navigation.session.NavigationSession.Repair;
import rgn.navigation.session.NavigationSession.Report;
import rgn.navigation.session.NavigationSession;
import rgn.support.Revision;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** Owner-thread repair and observed execution shared by Ground and Volume. */
public class NativeNavigationSession implements NavigationSession {
    private final NavigationPlan plan;
    private final MovementExecution execution;
    private final MemorySegment reportBuffer;
    private final long changedStates;
    private Arena snapshot;

    public NativeNavigationSession(NavigationPlan plan, Arena snapshot, long changedStates) {
        this.plan = plan;
        this.snapshot = snapshot;
        this.changedStates = changedStates;
        try (var access = PlanAccess.read(plan)) {
            execution = PlanAccess.sessionExecution(plan);
            reportBuffer = RgnSessionReport.allocate(access.lifetime());
        }
    }

    @FunctionalInterface
    public interface OpenSession {
        int open(Arena call, Arena lifetime, Arena snapshot, HostCallbacks callbacks,
                 MemorySegment handle, MemorySegment report);
    }

    @FunctionalInterface
    public interface Factory<S extends NativeNavigationSession> {
        S create(NavigationPlan plan, Arena snapshot, long changedStates);
    }

    public static <S extends NativeNavigationSession> S open(long changedStates, Factory<S> factory,
                                                             OpenSession open) {
        return open(null, new HostCallbacks(), changedStates, factory, open);
    }
    public static <S extends NativeNavigationSession> S open(Object retainedInputs,
                                                             HostCallbacks callbacks,
                                                             long changedStates, Factory<S> factory,
                                                             OpenSession open) {
        return open(retainedInputs, callbacks, null, changedStates, factory, open);
    }
    public static <S extends NativeNavigationSession> S open(Object retainedInputs,
                                                             HostCallbacks callbacks,
                                                             NavigationRegistryBindings.Call search,
                                                             long changedStates, Factory<S> factory,
                                                             OpenSession open) {
        var snapshot = Arena.ofConfined();
        NavigationPlan owner = null;
        boolean transferred = false;
        try {
            owner = NativePlan.open(true, retainedInputs, callbacks, search,
                                    (call, lifetime, callback, handle, report) -> {
                                        var output = RgnSessionReport.allocate(call);
                                        int status = open.open(call, lifetime, snapshot, callback,
                                                               handle, output);
                                        report.copyFrom(RgnSessionReport.plan(output));
                                        return status;
                                    });
            var result = factory.create(owner, snapshot, changedStates);
            transferred = true;
            return result;
        } finally {
            if (!transferred) {
                if (owner != null) {
                    owner.close();
                }
                snapshot.close();
            }
        }
    }

    public Optional<Statistics> sourceComposition() {
        return SourceCompositionWire.statistics(plan);
    }

    public PortCopy copySourcePorts(long[] ids, long maximumWireBytes) {
        return SourceCompositionWire.ports(plan, ids, maximumWireBytes);
    }

    public Report report() {
        try (var access = PlanAccess.read(plan)) {
            var status =
                NativeStatus.decode(RgnNative.rgnSessionReport(access.handle(), reportBuffer));
            checkAccess(status);
            var report = SessionWire.report(reportBuffer);
            if (status != report.plan().status()) {
                throw new LinkageError("RGN session report did not match its status " + status);
            }
            return report;
        }
    }

    public Report advance(long maximumSteps) {
        plan.advance(maximumSteps);
        return report();
    }

    /** Read the exact range if the source declares one. This does not consume planning work. */
    public Optional<CanonicalRange> canonicalRange() {
        try (var access = PlanAccess.borrow(plan)) {
            try (var call = Arena.ofConfined()) {
                var output = RgnSessionCanonicalRange.allocate(call);
                var status = NativeStatus.decode(
                    RgnNative.rgnSessionCanonicalRange(access.handle(), output));
                checkAccess(status);
                if (status == Status.UNSUPPORTED) {
                    return Optional.empty();
                }
                if (status != Status.READY) {
                    throw new PlanningException(new NavigationPlan.Report(status, 0, 0, 0, 0),
                                                null);
                }
                return Optional.of(new CanonicalRange(
                    GeometryWire.revision(RgnSessionCanonicalRange.source(output)),
                    RgnSessionCanonicalRange.states(output)));
            }
        }
    }

    public Optional<MovementPhase> phase(long index) { return plan.phase(index); }

    public Optional<SmoothingRevision> smoothingRevision() {
        try (var access = PlanAccess.read(plan); var call = Arena.ofConfined()) {
            var output = RgnSessionSmoothingRevision.allocate(call);
            var status =
                NativeStatus.decode(RgnNative.rgnSessionSmoothingRevision(access.handle(), output));
            return switch (status) {
                case READY ->
                    Optional.of(new SmoothingRevision(
                        GeometryWire.revision(RgnSessionSmoothingRevision.sequence(output)),
                        RgnSessionSmoothingRevision.episode(output)));
                case ABSENT, UNSUPPORTED -> Optional.empty();
                default ->
                    throw new PlanningException(new NavigationPlan.Report(status, 0, 0, 0, 0),
                                                null);
            };
        }
    }

    /** Smooth the future proposal under its exact episode and sequence. */
    public PlanSmoothing.Report smooth(long episode, PlanSmoothing.Input input) {
        return PlanAccess.smoothEpisode(plan, input, OptionalLong.of(episode), null);
    }

    /** Bind the configured HOST pass to the future proposal for this transaction. */
    public PlanSmoothing.Report smooth(long episode, PlanSmoothing.Input input,
                                       SmoothingPass.Strategy strategy) {
        return PlanAccess.smoothEpisode(plan, input, OptionalLong.of(episode),
                                        Objects.requireNonNull(strategy));
    }

    public PlanSmoothing.Report smoothWithRegistry(long episode, PlanSmoothing.Input input,
                                                   SmoothingRegistry registry) {
        return PlanAccess.smoothEpisodeWithRegistry(plan, input, OptionalLong.of(episode),
                                                    Objects.requireNonNull(registry));
    }

    /** Publish the revision already observed by the live validator. */
    public Status publishWorld(Revision world) {
        try (var access = PlanAccess.borrow(plan)) {
            try (var call = Arena.ofConfined()) {
                var revision = RgnRevision.allocate(call);
                GeometryWire.write(revision, world);
                return NativeStatus.decode(
                    RgnNative.rgnSessionPublishWorld(access.handle(), revision));
            }
        }
    }

    /** Borrow the complete list of affected canonical IDs for this call. */
    public Repair repair(Change change, long[] ids, MovementValidator validator) {
        return repair(change, OptionalLong.empty(), ids, validator, null);
    }

    /** Adopt the changed graph and a canonical departure from its source in one episode. */
    public Repair repair(Change change, long initial, long[] ids, MovementValidator validator) {
        return repair(change, OptionalLong.of(initial), ids, validator, null);
    }

    /** Adopt the validator and pose sampler together for the new immutable planning snapshot. */
    public Repair repair(Change change, long[] ids, MovementValidator validator, PoseSampler pose) {
        return repair(change, OptionalLong.empty(), ids, validator, Objects.requireNonNull(pose));
    }

    /** Adopt the new snapshot and canonical departure in the same repair. */
    public Repair repair(Change change, long initial, long[] ids, MovementValidator validator,
                         PoseSampler pose) {
        return repair(change, OptionalLong.of(initial), ids, validator,
                      Objects.requireNonNull(pose));
    }

    private Repair repair(Change change, OptionalLong initial, long[] ids,
                          MovementValidator validator, PoseSampler pose) {
        PlanAccess.checkOpen(plan);
        Objects.requireNonNull(validator);
        if (ids.length > changedStates || ids.length > change.inputBytes() / JAVA_LONG.byteSize()) {
            return new Repair(Status.MEMORY_LIMIT, Disposition.REFUSED, false, 0, report(),
                              Optional.empty());
        }
        try (var access = PlanAccess.borrow(plan)) {
            Arena staged = null;
            try (var call = Arena.ofConfined()) {
                staged = Arena.ofConfined();
                var validate = access.callbacks().validator(validator, staged);
                var output = RgnRepairReport.allocate(call);
                // Copy N IDs in O(N) time and temporary transfer bytes. The Java
                // buffer and native conversion are bounded separately by inputBytes.
                var changed =
                    ids.length == 0 ? MemorySegment.NULL : call.allocateFrom(JAVA_LONG, ids);
                var input = SessionWire.change(call, change);
                var departure = initial.isPresent()
                                    ? call.allocateFrom(JAVA_LONG, initial.getAsLong())
                                    : MemorySegment.NULL;
                var poseHost = MemorySegment.NULL;
                if (pose != null) {
                    poseHost = RgnSnapshotPoseHost.allocate(call);
                    OrientedFollowingWire.writeSnapshotPose(poseHost, staged, access.callbacks(),
                                                            pose);
                }
                int code = RgnNative.rgnSessionRepairWithPose(access.handle(), input, departure,
                                                              changed, ids.length, validate,
                                                              MemorySegment.NULL, poseHost, output);
                boolean committed = RgnRepairReport.committed(output) != 0;
                if (committed) {
                    var retired = snapshot;
                    snapshot = staged;
                    staged = null;
                    retired.close();
                }
                return repairResult(access, code, output);
            } finally {
                if (staged != null) {
                    staged.close();
                }
            }
        }
    }

    /**
     * Copy the complete canonical path under the current planning grant. The byte limit
     * covers Java transfer and native scratch. The supplied array is untouched on refusal.
     */
    public PathCopy copyPath(long[] states, long maximumBytes) {
        return copyPath(Objects.requireNonNull(states), null, maximumBytes);
    }

    /**
     * Copy IDs and incoming actions under the same planning grant and transfer limit.
     * The limit covers wire storage and native scratch. The resulting Java records
     * belong to the caller and are bounded by the supplied array length.
     */
    public PathCopy copyPathSteps(PathStep[] steps, long maximumBytes) {
        return copyPath(null, Objects.requireNonNull(steps), maximumBytes);
    }

    private PathCopy copyPath(long[] states, PathStep[] steps, long maximumBytes) {
        if (maximumBytes < 0) {
            throw new IllegalArgumentException("Negative path transfer limit");
        }
        try (var access = PlanAccess.borrow(plan)) {
            try (var call = Arena.ofConfined()) {
                boolean withActions = steps != null;
                int length = withActions ? steps.length : states.length;
                long stride = withActions ? RgnSessionPathStep.sizeof() : JAVA_LONG.byteSize();
                long transfer = stride * length;
                int capacity = transfer <= maximumBytes ? length : 0;
                var data = capacity == 0 ? MemorySegment.NULL
                           : withActions ? RgnSessionPathStep.allocateArray(capacity, call)
                                         : call.allocate(JAVA_LONG, capacity);
                var output = RgnSessionPath.allocate(call);
                long scratch = capacity == 0 ? 0 : maximumBytes - transfer;
                var status = NativeStatus.decode(
                    withActions ? RgnNative.rgnSessionCopyPathSteps(access.handle(), data, capacity,
                                                                    scratch, output)
                                : RgnNative.rgnSessionCopyPath(access.handle(), data, capacity,
                                                               scratch, output));
                checkAccess(status);
                long count = RgnSessionPath.states(output);
                if (status == Status.READY) {
                    if (count < 0 || count > capacity) {
                        throw new LinkageError("RGN path size exceeds the supplied capacity");
                    }
                    // O(N) readback for N complete steps. The optional action form
                    // owns N Java records in the caller's output, outside wire bytes.
                    if (withActions) {
                        for (int index = 0; index < count; index++) {
                            steps[index] =
                                SessionWire.pathStep(RgnSessionPathStep.asSlice(data, index));
                        }
                    } else {
                        for (int index = 0; index < count; index++) {
                            states[index] = data.getAtIndex(JAVA_LONG, index);
                        }
                    }
                }
                return new PathCopy(status, GeometryWire.revision(RgnSessionPath.source(output)),
                                    GeometryWire.revision(RgnSessionPath.graph(output)),
                                    GeometryWire.revision(RgnSessionPath.request(output)), count);
            }
        }
    }

    /** Select a canonical departure on the same graph under a new planning grant. */
    public Repair reanchor(Departure departure) {
        try (var access = PlanAccess.borrow(plan)) {
            try (var call = Arena.ofConfined()) {
                var output = RgnRepairReport.allocate(call);
                int status = RgnNative.rgnSessionReanchor(
                    access.handle(), SessionWire.departure(call, departure), output);
                return repairResult(access, status, output);
            }
        }
    }

    /**
     * Prepare a new episode from a confirmed, unowned stop.
     * A newer world revision requires a fresh sample of the exact stopped
     * state and an incident action for validating the connector.
     */
    public Repair reanchorFromStop(StoppedDeparture departure) {
        try (var access = PlanAccess.borrow(plan)) {
            try (var call = Arena.ofConfined()) {
                var output = RgnRepairReport.allocate(call);
                int status = RgnNative.rgnSessionReanchorFromStop(
                    access.handle(), SessionWire.stoppedDeparture(call, departure), output);
                return repairResult(access, status, output);
            }
        }
    }

    private Repair repairResult(PlanAccess.Borrow access, int code, MemorySegment output) {
        var status = NativeStatus.decode(code);
        checkAccess(status);
        boolean committed = RgnRepairReport.committed(output) != 0;
        var session = SessionWire.report(RgnRepairReport.session(output));
        var failure = access.callbackFailure();
        if (committed)
            access.adoptPreparationEpisode(session.plan(), failure);
        return new Repair(status, SessionWire.disposition(RgnRepairReport.disposition(output)),
                          committed, RgnRepairReport.updateWork(output), session,
                          Optional.ofNullable(failure));
    }

    public Admission admit(Revision identity, long maximumWork) {
        if (maximumWork < 0) {
            throw new IllegalArgumentException("Negative execution work grant");
        }
        try (var access = PlanAccess.borrow(plan)) {
            try (var call = Arena.ofConfined()) {
                var revision = RgnRevision.allocate(call);
                GeometryWire.write(revision, identity);
                var output = RgnSessionAdmissionReport.allocate(call);
                int code =
                    RgnNative.rgnSessionAdmit(access.handle(), revision, maximumWork, output);
                // Publish callback retirement before any Java report decoding:
                // C has replaced the prior policy even if decoding then throws.
                boolean committed = RgnSessionAdmissionReport.committed(output) != 0;
                if (committed)
                    access.retireFollowing();
                var status = NativeStatus.decode(code);
                var report = RgnSessionAdmissionReport.hasExecution(output) != 0
                                 ? Optional.of(NativeExecution.readNativeReport(
                                       execution, RgnSessionAdmissionReport.execution(output)))
                                 : Optional.<MovementExecution.Report>empty();
                return new Admission(status, committed, report,
                                     Optional.ofNullable(access.callbackFailure()));
            }
        }
    }

    public Optional<PathFollowing.Guide> followingGuide() { return FollowingWire.guide(plan); }

    public PathFollowing.Admission follow(PathFollowing.Request request) {
        Objects.requireNonNull(request);
        try (var access = PlanAccess.borrow(plan)) {
            return access.follow(execution, request);
        }
    }

    public Proposal propose(Observation observation, double step) {
        return execution.propose(observation, step);
    }

    /** Reuse the session's execution facade after a successful admission. */
    public MovementExecution execution() {
        PlanAccess.checkOpen(plan);
        return execution;
    }

    public MovementExecution.Report acknowledge(Receipt receipt) {
        return execution.acknowledge(receipt);
    }

    public MovementExecution.Report requestInterruption() {
        return execution.requestInterruption();
    }

    public SampleResult samplePending(long sequence, Revision currentSource, long maximumWork) {
        return execution.samplePending(sequence, currentSource, maximumWork);
    }

    private static void checkAccess(Status status) {
        if (status == Status.REENTRANT || status == Status.WRONG_THREAD) {
            throw new PlanningException(new NavigationPlan.Report(status, 0, 0, 0, 0), null);
        }
    }

    @Override
    public void close() {
        plan.close();
        if (snapshot.scope().isAlive()) {
            snapshot.close();
        }
    }
}
