// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.plan;

import java.util.Optional;
import java.util.Objects;
import rgn.internal.jni.motion.smoothing.NativeSmoothing;
import rgn.internal.jni.motion.smoothing.NativeSmoothingRegistry;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.internal.jni.navigation.NavigationValues.Problem;
import rgn.internal.jni.support.NativeOwner;
import rgn.movement.MovementModel.Candidate;
import rgn.movement.State;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.context.NavigationSourceComposition.Statistics;
import rgn.support.Revision;
import rgn.support.Status;

/** Actual static NavigationPlan with its retained work/PMR/inputs. No admission or host actuation.
 * Public factory cutover requires the full execution/smoothing/session migration. */
public final class NativePlan extends NativeOwner {
    public enum Phase { PLANNING, READY, FAILED, CANCELLED }
    public record Limits(long work, long maximumBytes, long maximumHandleBytes) {
        public Limits {
            if (work < 0 || maximumBytes < 0 || maximumHandleBytes < 0)
                throw new IllegalArgumentException("Negative plan limit");
        }
    }
    public record Search(Revision revision, SearchQuery.Phase phase, long pathSize, double cost,
                         SearchQuery.Statistics statistics) {}
    public record
        SequenceStatistics(long work, long phases, long peakTemporaryBytes, long retainedBytes,
                           long peakRetainedBytes, long controlBytes) {}
    public record Snapshot(Phase phase, Search search, SequenceStatistics sequence,
                           long peakPathBytes, long peakAssemblyBytes, long sourceResidentBytes,
                           long sourcePeakBytes, long sourceControlBytes, long controlBytes) {}
    public record
        Report(Status status, Problem problem, long work, long handleBytes, long residentBytes,
               long peakBytes, Optional<Snapshot> snapshot, Optional<Throwable> failure) {}
    public record Build(Report report, Optional<NativePlan> plan) {}
    public record
        Sequence(Revision revision, Revision source, Optional<Revision> query, State initial,
                 State terminal, long body, long phases, double duration, double cost) {}
    public record PreparedPhase(Candidate candidate, double begin, double end) {}

    private NativePlan(long handle) { super(handle); }
    public Report report() {
        long handle = enter();
        try {
            return reportValue(handle);
        } finally {
            leave();
        }
    }
    public Report advance(long maximumExpansions) {
        if (maximumExpansions < 0)
            throw new IllegalArgumentException("Negative search slice");
        long handle = enter();
        try {
            return advanceValue(handle, maximumExpansions);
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
    /** Actual opening composition counters, absent for non-composed sources. */
    public Optional<Statistics> composition() {
        long handle = enter();
        try {
            return compositionValue(handle);
        } finally {
            leave();
        }
    }
    public Optional<Sequence> sequence() {
        long handle = enter();
        try {
            return sequenceValue(handle);
        } finally {
            leave();
        }
    }
    public Optional<PreparedPhase> phase(long index) {
        if (index < 0)
            throw new IllegalArgumentException("Negative phase index");
        long handle = enter();
        try {
            return phaseValue(handle, index);
        } finally {
            leave();
        }
    }
    public NativeSmoothing.Report smooth(NativeSmoothingRegistry registry,
                                         PlanSmoothing.Input input) {
        Objects.requireNonNull(registry);
        Objects.requireNonNull(input);
        long handle = enter();
        try {
            return smoothValue(handle, registry, input);
        } finally {
            leave();
        }
    }
    private static native NativeSmoothing.Report
    smoothValue(long handle, NativeSmoothingRegistry registry, PlanSmoothing.Input input);
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native Report reportValue(long handle);
    private static native Report advanceValue(long handle, long maximumExpansions);
    private static native Report cancelValue(long handle);
    private static native Optional<Statistics> compositionValue(long handle);
    private static native Optional<Sequence> sequenceValue(long handle);
    private static native Optional<PreparedPhase> phaseValue(long handle, long index);
    private static native void destroyValue(long handle);
}
