// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.session;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import rgn.internal.jni.navigation.NavigationValues.Problem;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.search.NativeChanges;
import rgn.internal.jni.support.NativeOwner;
import rgn.movement.MovementWorld;
import rgn.navigation.context.NavigationSourceComposition.Statistics;
import rgn.navigation.search.IncrementalQuery.Disposition;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.session.NavigationSession.PathStep;
import rgn.support.Revision;
import rgn.support.Status;

/** Actual NavigationSession planning/repair owner. No public-interface stand-in or actuation.
 * Admission/receipts will use this same C++ session; public cutover remains open. */
public final class NativeSession extends NativeOwner {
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
    public record Limits(long work, long maximumBytes, long maximumHandleBytes) {
        public Limits {
            if (work < 0 || maximumBytes < 0 || maximumHandleBytes < 0)
                throw new IllegalArgumentException("Negative session limit");
        }
    }
    public record Controls(long handleBytes, long updateBytes, long reanchorBytes) {}
    public record MutationLimits(long work, long maximumControlBytes) {
        public MutationLimits {
            if (work < 0 || maximumControlBytes < 0)
                throw new IllegalArgumentException("Negative mutation limit");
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
    public record Ports(Status status, long work, long[] ids) {}
    private NativeSession(long handle) { super(handle); }
    public static Controls controls() { return controlsValue(); }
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
    public Ports ports(long work, long maximumOutputBytes) {
        if (work < 0 || maximumOutputBytes < 0)
            throw new IllegalArgumentException("Negative port cap");
        long handle = enter();
        try {
            return portsValue(handle, work, maximumOutputBytes);
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native Controls controlsValue();
    private static native Report reportValue(long handle);
    private static native Report advanceValue(long handle, long maximumSteps);
    private static native Report cancelValue(long handle);
    private static native Mutation updateValue(long handle, MovementWorld snapshot,
                                               NativeChanges changes, Revision request,
                                               OptionalLong initial, MutationLimits limits);
    private static native Mutation reanchorValue(long handle, long initial, Revision request,
                                                 MutationLimits limits);
    private static native Optional<NativePlan.Sequence> sequenceValue(long handle);
    private static native Optional<NativePlan.PreparedPhase> phaseValue(long handle, long index);
    private static native Path pathValue(long handle, long maximumSteps, long maximumBytes);
    private static native Ports portsValue(long handle, long work, long maximumOutputBytes);
    private static native void destroyValue(long handle);
}
