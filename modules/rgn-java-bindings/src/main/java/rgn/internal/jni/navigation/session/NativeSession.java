// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.session;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import rgn.internal.jni.motion.smoothing.NativeSmoothing;
import rgn.internal.jni.motion.smoothing.NativeSmoothingRegistry;
import rgn.internal.jni.motion.smoothing.BoundSmoothingRegistry;
import rgn.motion.smoothing.SmoothingRegistry;
import rgn.motion.smoothing.SmoothingPass;
import rgn.motion.following.PathFollowing;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.jni.navigation.following.NativeFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.internal.jni.navigation.NavigationValues.Problem;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.search.NativeChanges;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.support.NativeOwner;
import rgn.movement.MovementWorld;
import rgn.movement.Observation;
import rgn.navigation.NavigationFrame;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.NavigationSourceComposition.Statistics;
import rgn.navigation.search.IncrementalQuery.Disposition;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.mixed.MixedSession;
import rgn.navigation.context.NavigationSourceComposition.PortCopy;
import rgn.navigation.session.NavigationSession.PathStep;
import rgn.support.Revision;
import rgn.support.Status;

/** Actual C++ planning, repair and execution owner. Host effects require explicit receipts.
 * Public factory/DSL cutover remains open. */
public final class NativeSession extends NativeOwner implements NativeExecution.Owner {
    public enum Phase { PLANNING, READY, NO_PATH, FAILED, CANCELLED }
    public enum Creation {
        READY,
        UNKNOWN_STRATEGY,
        INVALID_INPUT,
        INVALID_FACTORY,
        ALLOCATION_FAILURE,
        CALLBACK_FAILURE
    }
    public record Revisions(Revision source, Revision graph, Revision request) {
        public Revisions {
            Objects.requireNonNull(source);
            Objects.requireNonNull(graph);
            Objects.requireNonNull(request);
        }
    }
    /** One retained planning grant, aggregate PMR payload and fixed owner/grant control.
     * Shared geometry/models, host/JVM storage and allocator metadata are separate. */
    public record Limits(long work, long maximumBytes, long maximumHandleBytes, long consumedWork) {
        public Limits(long work, long maximumBytes, long maximumHandleBytes) {
            this(work, maximumBytes, maximumHandleBytes, 0);
        }
        public Limits {
            if (work < 0 || maximumBytes < 0 || maximumHandleBytes < 0 || consumedWork < 0 ||
                consumedWork > work)
                throw new IllegalArgumentException("Negative session limit");
        }
    }
    public record Controls(long handleBytes, long updateBytes, long reanchorBytes) {
        public long admissionBytes() { return admissionBytesValue(); }
    }
    /** One logical grant, including an already consumed conversion prefix. No renewed allowance. */
    public record MutationLimits(long work, long maximumControlBytes, long consumed) {
        public MutationLimits(long work, long maximumControlBytes) {
            this(work, maximumControlBytes, 0);
        }
        public MutationLimits {
            if (work < 0 || maximumControlBytes < 0 || consumed < 0 || consumed > work)
                throw new IllegalArgumentException("Invalid mutation grant or control limit");
        }
    }
    /** Canonical departure; only the session's own applied interruption can qualify it. */
    public record StoppedDeparture(Observation observation, long anchor, OptionalLong connector) {
        public StoppedDeparture {
            Objects.requireNonNull(observation);
            Objects.requireNonNull(connector);
        }
    }
    public record Incremental(NativePlan.Search search, Revision graph, long episode,
                              long totalWork, long peakScratchBytes, long pendingChangedStates) {}
    public record Memory(long peakPathBytes, long peakAssemblyBytes, long sourceResidentBytes,
                         long sourcePeakBytes, long sourceControlBytes, long graphControlBytes,
                         long controlBytes, long peakUpdateBytes) {}
    public record
        Snapshot(Phase phase, Incremental search, Revision source, long initial, long terminal,
                 NativePlan.SequenceStatistics sequence, Memory memory, long planningWork,
                 Revision snapshotWorld, Revision liveWorld, Optional<Statistics> composition,
                 OptionalLong canonicalStates, OptionalDouble stopConnectorCost) {}
    public record
        Report(Status status, Problem problem, long work, long handleBytes, long residentBytes,
               long peakBytes, Optional<Snapshot> snapshot, Optional<Throwable> failure) {}
    public record Build(Report report, Creation creation, Optional<NativeSession> session) {}
    public record
        Mutation(Status status, Disposition disposition, SearchQuery.Phase problem,
                 boolean committed, long work, Problem navigationProblem, Report current) {}
    public record Path(Status status, Report report, long requiredSteps, List<PathStep> steps) {
        public Path { steps = List.copyOf(steps); }
    }
    private NativeSession(long handle) { super(handle); }
    public MixedSession.Ports mixedPorts() {
        long handle = enter();
        try {
            var copied = mixedPortsValue(handle);
            return new MixedSession.Ports(copied.source(), copied.departure(), copied.arrival());
        } finally {
            leave();
        }
    }
    public static Controls controls() { return controlsValue(); }
    public static long pathStepBytes() { return pathStepBytesValue(); }
    public Report report() {
        long handle = enter();
        try {
            return reportValue(handle);
        } finally {
            leave();
        }
    }
    public Report advance(long maximumSteps) {
        if (maximumSteps < 0)
            throw new IllegalArgumentException("Negative session slice");
        long handle = enter();
        try {
            return advanceValue(handle, maximumSteps);
        } finally {
            leave();
        }
    }
    public NavigationFrame.Result<Report> advanceFrame(NavigationFrame.Limits limits) {
        long handle = enter();
        try {
            return advanceFrameValue(handle, limits.maximumSteps(), limits.maximumElapsedNanos());
        } finally {
            leave();
        }
    }
    public Report cancel() {
        long handle = enter();
        try {
            return cancelValue(handle);
        } finally {
            leave();
        }
    }
    public Mutation update(MovementWorld snapshot, NativeChanges changes, Revision request,
                           OptionalLong initial, MutationLimits limits) {
        Objects.requireNonNull(snapshot);
        Objects.requireNonNull(changes);
        Objects.requireNonNull(request);
        Objects.requireNonNull(initial);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return updateValue(handle, snapshot, changes, request, initial, limits);
        } finally {
            leave();
        }
    }
    public Mutation reanchor(long initial, Revision request, MutationLimits limits) {
        Objects.requireNonNull(request);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return reanchorValue(handle, initial, request, limits);
        } finally {
            leave();
        }
    }
    public Mutation reanchorFromStop(StoppedDeparture departure, Revision request,
                                     MutationLimits limits) {
        Objects.requireNonNull(departure);
        Objects.requireNonNull(request);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return reanchorStoppedValue(handle, departure, request, limits);
        } finally {
            leave();
        }
    }
    public Optional<NativePlan.Sequence> sequence() {
        long handle = enter();
        try {
            return sequenceValue(handle);
        } finally {
            leave();
        }
    }
    public Optional<NativePlan.PreparedPhase> phase(long index) {
        if (index < 0)
            throw new IllegalArgumentException("Negative phase index");
        long handle = enter();
        try {
            return phaseValue(handle, index);
        } finally {
            leave();
        }
    }
    /** Uses the current native grant. Caps steps and temporary native path payload;
     * JVM record/list overhead is excluded. A refused copy retains the planning phase. */
    public Path path(long maximumSteps, long maximumBytes) {
        if (maximumSteps < 0 || maximumBytes < 0)
            throw new IllegalArgumentException("Negative path cap");
        long handle = enter();
        try {
            return pathValue(handle, maximumSteps, maximumBytes);
        } finally {
            leave();
        }
    }
    public PortCopy copySourcePorts(long[] ids, long maximumOutputBytes) {
        Objects.requireNonNull(ids);
        if (maximumOutputBytes < 0)
            throw new IllegalArgumentException("Negative port cap");
        long handle = enter();
        try {
            return copySourcePortsValue(handle, ids, maximumOutputBytes);
        } finally {
            leave();
        }
    }
    public NativeExecution.Admission admit(Revision execution, MutationLimits limits) {
        Objects.requireNonNull(execution);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return admitValue(handle, execution, limits);
        } finally {
            leave();
        }
    }
    public NativeFollowing.Result follow(NativeRegistry registry, Revision execution,
                                         NativeFollowing.Input input,
                                         NativeFollowing.Limits limits) {
        Objects.requireNonNull(registry);
        return followWith(registry, execution, input, limits);
    }
    public NativeFollowing.Result follow(Revision execution, NativeFollowing.Input input,
                                         NativeFollowing.Limits limits) {
        return followWith(null, execution, input, limits);
    }
    public Optional<PathFollowing.Guide> followingGuide() {
        long handle = enter();
        try {
            return followingGuideValue(handle);
        } finally {
            leave();
        }
    }
    private NativeFollowing.Result followWith(NativeRegistry registry, Revision execution,
                                              NativeFollowing.Input input,
                                              NativeFollowing.Limits limits) {
        Objects.requireNonNull(execution);
        Objects.requireNonNull(input);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return followValue(handle, registry, execution, input, limits);
        } finally {
            leave();
        }
    }
    public NativeSmoothing.Report smooth(NativeSmoothingRegistry registry,
                                         PlanSmoothing.Input input) {
        Objects.requireNonNull(registry);
        return smooth(registry, input, null);
    }
    public NativeSmoothing.Report smooth(PlanSmoothing.Input input) {
        return smooth(null, input, null);
    }
    /** Borrow the HOST strategy for this call, retaining neither callback nor extra grant. */
    public NativeSmoothing.Report smooth(PlanSmoothing.Input input, SmoothingPass.Strategy host) {
        return smooth(null, input, Objects.requireNonNull(host));
    }
    private NativeSmoothing.Report smooth(NativeSmoothingRegistry registry,
                                          PlanSmoothing.Input input, SmoothingPass.Strategy host) {
        Objects.requireNonNull(input);
        long handle = enter();
        try {
            return smoothValue(handle, registry, input, host);
        } finally {
            leave();
        }
    }
    /** The public registry borrows its sole native owner for this transaction. */
    public NativeSmoothing.Report smooth(SmoothingRegistry registry, PlanSmoothing.Input input) {
        return BoundSmoothingRegistry.withRegistry(registry, owner -> smooth(owner, input));
    }
    private static native NativeSmoothing.Report smoothValue(long handle,
                                                             NativeSmoothingRegistry registry,
                                                             PlanSmoothing.Input input,
                                                             SmoothingPass.Strategy host);
    @Override
    protected void destroy(long handle) {
        if (!destroyValue(handle))
            throw new PlanningException(
                new NavigationPlan.Report(Status.AUTHORITY_UNRESOLVED, 0, 0, 0, 0), null);
    }
    private static native Controls controlsValue();
    private static native long pathStepBytesValue();
    private static native long admissionBytesValue();
    private static native Report reportValue(long handle);
    private static native NavigationFrame.Result<Report>
    advanceFrameValue(long handle, long maximumSteps, long maximumElapsedNanos);
    private static native Report advanceValue(long handle, long maximumSteps);
    private static native Report cancelValue(long handle);
    private static native Mutation updateValue(long handle, MovementWorld snapshot,
                                               NativeChanges changes, Revision request,
                                               OptionalLong initial, MutationLimits limits);
    private static native Mutation reanchorValue(long handle, long initial, Revision request,
                                                 MutationLimits limits);
    private static native Mutation reanchorStoppedValue(long handle, StoppedDeparture departure,
                                                        Revision request, MutationLimits limits);
    private static native Optional<NativePlan.Sequence> sequenceValue(long handle);
    private static native Optional<NativePlan.PreparedPhase> phaseValue(long handle, long index);
    private static native Path pathValue(long handle, long maximumSteps, long maximumBytes);
    private static native PortCopy copySourcePortsValue(long handle, long[] ids,
                                                        long maximumOutputBytes);
    private static native NativeExecution.Admission admitValue(long handle, Revision execution,
                                                               MutationLimits limits);
    private static native NativeFollowing.Result followValue(long handle, NativeRegistry registry,
                                                             Revision execution,
                                                             NativeFollowing.Input input,
                                                             NativeFollowing.Limits limits);
    private static native Optional<PathFollowing.Guide> followingGuideValue(long handle);
    private static native SessionPorts mixedPortsValue(long handle);
    private static native boolean destroyValue(long handle);
}
