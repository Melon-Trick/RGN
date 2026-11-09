// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.GroundExecution.Observation;
import rgn.GroundExecution.Proposal;
import rgn.GroundExecution.Receipt;
import rgn.GroundExecution.SampleResult;
import rgn.GroundHost.Validator;
import rgn.GroundPlanner.HostCallbacks;
import rgn.GroundPlanner.Plan;
import rgn.GroundPlanner.PlanningException;
import rgn.GroundSession.Admission;
import rgn.GroundSession.Change;
import rgn.GroundSession.Disposition;
import rgn.GroundSession.Repair;
import rgn.GroundSession.Report;
import rgn.OrientedFollowing.PoseSampler;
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
import rgn.internal.transport.NativeStatus;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.SmoothingPass;
import rgn.movement.MovementPhase;
import rgn.support.Revision;
import rgn.support.Status;

import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** Owner-thread repair and observed execution shared by Ground and Volume. */
public class NavigationSession implements AutoCloseable {
    public enum Strategy {
        LPA_STAR(RgnNative.rgnLpaStar()),
        D_STAR_LITE(RgnNative.rgnDStarLite()),
        D_STAR(RgnNative.rgnDStar());

        final int wire;

        Strategy(int wire) {
            this.wire = wire;
        }
    }

    public record PathCopy(Status status, Revision source, Revision graph, Revision request, long states) {}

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

    public record StoppedDeparture(Departure departure, Observation observation, OptionalLong connector) {}

    private final Plan plan;
    private final GroundExecution execution;
    private final MemorySegment reportBuffer;
    private final long changedStates;
    private Arena snapshot;

    NavigationSession(Plan plan, Arena snapshot, long changedStates) {
        this.plan = plan;
        this.snapshot = snapshot;
        this.changedStates = changedStates;
        execution = new GroundExecution(plan, plan.handle(), plan.lifetime());
        reportBuffer = RgnSessionReport.allocate(plan.lifetime());
    }

    @FunctionalInterface
    interface OpenSession {
        int open(Arena call, Arena lifetime, Arena snapshot, HostCallbacks callbacks,
                 MemorySegment handle, MemorySegment report);
    }

    @FunctionalInterface
    interface Factory<S extends NavigationSession> {
        S create(Plan plan, Arena snapshot, long changedStates);
    }

    static <S extends NavigationSession> S open(long changedStates, Factory<S> factory, OpenSession open) {
        var snapshot = Arena.ofConfined();
        Plan owner = null;
        boolean transferred = false;
        try {
            owner = GroundPlanner.openNative(true, (call, lifetime, callbacks, handle, report) -> {
                var output = RgnSessionReport.allocate(call);
                int status = open.open(call, lifetime, snapshot, callbacks, handle, output);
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

    public Report report() {
        plan.requireOpen();
        var status = NativeStatus.decode(RgnNative.rgnSessionReport(plan.handle(), reportBuffer));
        checkAccess(status);
        var report = SessionWire.report(reportBuffer);
        if (status != report.plan().status()) {
            throw new LinkageError("RGN session report did not match its status " + status);
        }
        return report;
    }

    public Report advance(long maximumSteps) {
        plan.advance(maximumSteps);
        return report();
    }

    /** Read the exact range if the source declares one. This does not consume planning work. */
    public Optional<CanonicalRange> canonicalRange() {
        plan.enterNative();
        try (var call = Arena.ofConfined()) {
            var output = RgnSessionCanonicalRange.allocate(call);
            var status = NativeStatus.decode(RgnNative.rgnSessionCanonicalRange(plan.handle(), output));
            checkAccess(status);
            if (status == Status.UNSUPPORTED) {
                return Optional.empty();
            }
            if (status != Status.READY) {
                throw new PlanningException(new GroundPlanner.Report(status, 0, 0, 0, 0), null);
            }
            return Optional.of(new CanonicalRange(GroundWire.revision(RgnSessionCanonicalRange.source(output)),
                RgnSessionCanonicalRange.states(output)));
        } finally {
            plan.leaveNative();
        }
    }

    public Optional<MovementPhase> phase(long index) {
        return plan.phase(index);
    }

    public Optional<SmoothingRevision> smoothingRevision() {
        plan.requireOpen();
        try (var call = Arena.ofConfined()) {
            var output = RgnSessionSmoothingRevision.allocate(call);
            var status = NativeStatus.decode(RgnNative.rgnSessionSmoothingRevision(plan.handle(), output));
            return switch (status) {
                case READY -> Optional.of(new SmoothingRevision(
                    GroundWire.revision(RgnSessionSmoothingRevision.sequence(output)),
                    RgnSessionSmoothingRevision.episode(output)));
                case ABSENT, UNSUPPORTED -> Optional.empty();
                default -> throw new PlanningException(new GroundPlanner.Report(status, 0, 0, 0, 0), null);
            };
        }
    }

    /** Smooth the future proposal under its exact episode and sequence. */
    public PlanSmoothing.Report smooth(long episode, PlanSmoothing.Input input) {
        return plan.smooth(input, OptionalLong.of(episode), null);
    }

    /** Bind the configured HOST pass to the future proposal for this transaction. */
    public PlanSmoothing.Report smooth(long episode, PlanSmoothing.Input input, SmoothingPass.Strategy strategy) {
        return plan.smooth(input, OptionalLong.of(episode), Objects.requireNonNull(strategy));
    }

    /** Publish the revision already observed by the live validator. */
    public Status publishWorld(Revision world) {
        plan.enterNative();
        try (var call = Arena.ofConfined()) {
            var revision = RgnRevision.allocate(call);
            GroundWire.write(revision, world);
            return NativeStatus.decode(RgnNative.rgnSessionPublishWorld(plan.handle(), revision));
        } finally {
            plan.leaveNative();
        }
    }

    /** Borrow the complete list of affected canonical IDs for this call. */
    public Repair repair(Change change, long[] ids, Validator validator) {
        return repair(change, OptionalLong.empty(), ids, validator, null);
    }

    /** Adopt the changed graph and a canonical departure from its source in one episode. */
    public Repair repair(Change change, long initial, long[] ids, Validator validator) {
        return repair(change, OptionalLong.of(initial), ids, validator, null);
    }

    /** Adopt the validator and pose sampler together for the new immutable planning snapshot. */
    public Repair repair(Change change, long[] ids, Validator validator, PoseSampler pose) {
        return repair(change, OptionalLong.empty(), ids, validator, Objects.requireNonNull(pose));
    }

    /** Adopt the new snapshot and canonical departure in the same repair. */
    public Repair repair(Change change, long initial, long[] ids, Validator validator, PoseSampler pose) {
        return repair(change, OptionalLong.of(initial), ids, validator, Objects.requireNonNull(pose));
    }

    private Repair repair(Change change, OptionalLong initial, long[] ids, Validator validator, PoseSampler pose) {
        plan.requireOpen();
        Objects.requireNonNull(validator);
        if (ids.length > changedStates || ids.length > change.inputBytes() / JAVA_LONG.byteSize()) {
            return new Repair(Status.MEMORY_LIMIT, Disposition.REFUSED, false, 0, report(),
                Optional.empty());
        }
        plan.enterNative();
        Arena staged = null;
        try (var call = Arena.ofConfined()) {
            staged = Arena.ofConfined();
            var validate = plan.callbacks().validator(validator, staged);
            var output = RgnRepairReport.allocate(call);
            // Copy N IDs in O(N) time and temporary transfer bytes. The Java
            // buffer and native conversion are bounded separately by inputBytes.
            var changed = ids.length == 0 ? MemorySegment.NULL : call.allocateFrom(JAVA_LONG, ids);
            var input = SessionWire.change(call, change);
            var departure = initial.isPresent() ? call.allocateFrom(JAVA_LONG, initial.getAsLong()) : MemorySegment.NULL;
            var poseHost = MemorySegment.NULL;
            if (pose != null) {
                poseHost = RgnSnapshotPoseHost.allocate(call);
                OrientedFollowing.writeSnapshotPose(poseHost, staged, plan.callbacks(), pose);
            }
            int code = RgnNative.rgnSessionRepairWithPose(plan.handle(), input, departure, changed, ids.length,
                validate, MemorySegment.NULL, poseHost, output);
            boolean committed = RgnRepairReport.committed(output) != 0;
            if (committed) {
                var retired = snapshot;
                snapshot = staged;
                staged = null;
                retired.close();
            }
            return repairResult(code, output);
        } finally {
            try {
                if (staged != null) {
                    staged.close();
                }
            } finally {
                plan.leaveNative();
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
        plan.enterNative();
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
            var status = NativeStatus.decode(withActions
                ? RgnNative.rgnSessionCopyPathSteps(plan.handle(), data, capacity, scratch, output)
                : RgnNative.rgnSessionCopyPath(plan.handle(), data, capacity, scratch, output));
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
                        steps[index] = SessionWire.pathStep(RgnSessionPathStep.asSlice(data, index));
                    }
                } else {
                    for (int index = 0; index < count; index++) {
                        states[index] = data.getAtIndex(JAVA_LONG, index);
                    }
                }
            }
            return new PathCopy(status, GroundWire.revision(RgnSessionPath.source(output)),
                GroundWire.revision(RgnSessionPath.graph(output)), GroundWire.revision(RgnSessionPath.request(output)),
                count);
        } finally {
            plan.leaveNative();
        }
    }

    /** Select a canonical departure on the same graph under a new planning grant. */
    public Repair reanchor(Departure departure) {
        plan.enterNative();
        try (var call = Arena.ofConfined()) {
            var output = RgnRepairReport.allocate(call);
            int status = RgnNative.rgnSessionReanchor(plan.handle(), SessionWire.departure(call, departure), output);
            return repairResult(status, output);
        } finally {
            plan.leaveNative();
        }
    }

    /**
     * Prepare a new episode from a confirmed, unowned stop.
     * A newer world revision requires a fresh sample of the exact stopped
     * state and an incident action for validating the connector.
     */
    public Repair reanchorFromStop(StoppedDeparture departure) {
        plan.enterNative();
        try (var call = Arena.ofConfined()) {
            var output = RgnRepairReport.allocate(call);
            int status = RgnNative.rgnSessionReanchorFromStop(plan.handle(),
                SessionWire.stoppedDeparture(call, departure), output);
            return repairResult(status, output);
        } finally {
            plan.leaveNative();
        }
    }

    private Repair repairResult(int code, MemorySegment output) {
        var status = NativeStatus.decode(code);
        checkAccess(status);
        return new Repair(status, Disposition.fromWire(RgnRepairReport.disposition(output)),
            RgnRepairReport.committed(output) != 0, RgnRepairReport.updateWork(output),
            SessionWire.report(RgnRepairReport.session(output)), Optional.ofNullable(plan.callbackFailure()));
    }

    public Admission admit(Revision identity, long maximumWork) {
        if (maximumWork < 0) {
            throw new IllegalArgumentException("Negative execution work grant");
        }
        plan.enterNative();
        try (var call = Arena.ofConfined()) {
            var revision = RgnRevision.allocate(call);
            GroundWire.write(revision, identity);
            var output = RgnSessionAdmissionReport.allocate(call);
            var status = NativeStatus.decode(RgnNative.rgnSessionAdmit(plan.handle(), revision, maximumWork, output));
            var report = RgnSessionAdmissionReport.hasExecution(output) != 0
                ? Optional.of(execution.readNativeReport(RgnSessionAdmissionReport.execution(output)))
                : Optional.<GroundExecution.Report>empty();
            return new Admission(status, RgnSessionAdmissionReport.committed(output) != 0, report,
                Optional.ofNullable(plan.callbackFailure()));
        } finally {
            plan.leaveNative();
        }
    }

    public Optional<PathFollowing.Guide> followingGuide() {
        return PathFollowing.guide(plan);
    }

    public PathFollowing.Admission follow(PathFollowing.Request request) {
        Objects.requireNonNull(request);
        plan.enterNative();
        try {
            return PathFollowing.admit(plan, execution, request);
        } finally {
            plan.leaveNative();
        }
    }

    public Proposal propose(Observation observation, double step) {
        return execution.propose(observation, step);
    }

    /** Reuse the session's execution facade after a successful admission. */
    public GroundExecution execution() {
        plan.requireOpen();
        return execution;
    }

    public GroundExecution.Report acknowledge(Receipt receipt) {
        return execution.acknowledge(receipt);
    }

    public GroundExecution.Report requestInterruption() {
        return execution.requestInterruption();
    }

    public SampleResult samplePending(long sequence, Revision currentSource, long maximumWork) {
        return execution.samplePending(sequence, currentSource, maximumWork);
    }

    private static void checkAccess(Status status) {
        if (status == Status.REENTRANT || status == Status.WRONG_THREAD) {
            throw new PlanningException(new GroundPlanner.Report(status, 0, 0, 0, 0), null);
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
