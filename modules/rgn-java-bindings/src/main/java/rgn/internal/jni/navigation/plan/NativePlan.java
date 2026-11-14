// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.plan;

import java.util.Optional;
import java.util.Objects;
import rgn.internal.jni.movement.NativeEngagement;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.execution.NativeStop;
import rgn.internal.jni.navigation.following.NativeFollowing;
import rgn.internal.jni.motion.smoothing.NativeSmoothing;
import rgn.internal.jni.motion.smoothing.NativeSmoothingRegistry;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.internal.jni.navigation.NavigationValues.Problem;
import rgn.internal.jni.support.NativeOwner;
import rgn.movement.MovementModel.Candidate;
import rgn.movement.State;
import rgn.movement.Observation;
import rgn.navigation.search.SearchQuery;
import rgn.movement.MovementStatus;
import rgn.navigation.execution.MovementExecution.RegionalFrontier;
import rgn.navigation.context.NavigationSourceComposition.Statistics;
import rgn.support.Revision;
import rgn.support.Status;

/** Actual static plan and its single execution slot, sharing the original grant/PMR/inputs.
 * Host effects require explicit receipts. Public factory/DSL cutover remains open. */
public final class NativePlan extends NativeOwner implements NativeExecution.Owner {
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
    /** Combined current/staged window payload, or this plan's untransferred window. */
    public long regionalResidentBytes() {
        long handle = enter();
        try {
            return regionalBytesValue(handle);
        } finally {
            leave();
        }
    }
    public Optional<RegionalFrontier> regionalFrontier() {
        long handle = enter();
        try {
            return regionalFrontierValue(handle);
        } finally {
            leave();
        }
    }
    /** Commit the native transfer only. Close the consumed successor handle after success;
     * the authority retains its allocator until the actual sequence retires. */
    public MovementStatus stageRegional(NativePlan successor, Revision permit, long maximumBytes) {
        Objects.requireNonNull(successor);
        Objects.requireNonNull(permit);
        if (maximumBytes < 0)
            throw new IllegalArgumentException("Negative regional allowance");
        long handle = enter();
        try {
            return stageRegionalValue(handle, successor, permit, maximumBytes);
        } finally {
            leave();
        }
    }
    public NativeExecution.Result proposeRegionalContinuation(Observation current,
                                                              Revision permit) {
        Objects.requireNonNull(current);
        Objects.requireNonNull(permit);
        long handle = enter();
        try {
            return regionalContinuationValue(handle, current, permit);
        } finally {
            leave();
        }
    }
    public NativeExecution.Admission admit(Revision execution) {
        Objects.requireNonNull(execution);
        long handle = enter();
        try {
            return admitValue(handle, execution);
        } finally {
            leave();
        }
    }
    public NativeFollowing.Result follow(NativeRegistry registry, Revision execution,
                                         NativeFollowing.Input input,
                                         NativeFollowing.PreparationLimits limits) {
        Objects.requireNonNull(registry);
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
    @Override
    public NativeExecution.Result execution() {
        long handle = enter();
        try {
            return executionValue(handle);
        } finally {
            leave();
        }
    }
    @Override
    public NativeExecution.Result propose(Observation observation, double step) {
        Objects.requireNonNull(observation);
        long handle = enter();
        try {
            return proposeValue(handle, observation, step);
        } finally {
            leave();
        }
    }
    @Override
    public NativeExecution.Result acknowledge(NativeExecution.Receipt receipt) {
        Objects.requireNonNull(receipt);
        long handle = enter();
        try {
            return acknowledgeValue(handle, receipt);
        } finally {
            leave();
        }
    }
    @Override
    public NativeExecution.Result requestInterruption() {
        long handle = enter();
        try {
            return interruptValue(handle);
        } finally {
            leave();
        }
    }
    @Override
    public NativeExecution.Result pending() {
        long handle = enter();
        try {
            return pendingValue(handle);
        } finally {
            leave();
        }
    }
    @Override
    public NativeExecution.Samples samplePending(long sequence, Revision source,
                                                 NativeExecution.SamplingLimits limits) {
        Objects.requireNonNull(source);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return samplePendingValue(handle, sequence, source, limits);
        } finally {
            leave();
        }
    }
    @Override
    public NativeEngagement.Build engagement(long maximumHandleBytes) {
        if (maximumHandleBytes < 0)
            throw new IllegalArgumentException("Negative engagement cap");
        long handle = enter();
        try {
            return engagementValue(handle, maximumHandleBytes);
        } finally {
            leave();
        }
    }
    @Override
    public NativeStop.Build stopped(long maximumHandleBytes) {
        if (maximumHandleBytes < 0)
            throw new IllegalArgumentException("Negative stop cap");
        long handle = enter();
        try {
            return stoppedValue(handle, maximumHandleBytes);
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
    private static native long regionalBytesValue(long handle);
    private static native Optional<RegionalFrontier> regionalFrontierValue(long handle);
    private static native MovementStatus stageRegionalValue(long handle, NativePlan successor,
                                                            Revision permit, long maximumBytes);
    private static native NativeExecution.Result
    regionalContinuationValue(long handle, Observation current, Revision permit);
    private static native Report reportValue(long handle);
    private static native Report advanceValue(long handle, long maximumExpansions);
    private static native Report cancelValue(long handle);
    private static native Optional<Statistics> compositionValue(long handle);
    private static native Optional<Sequence> sequenceValue(long handle);
    private static native Optional<PreparedPhase> phaseValue(long handle, long index);
    private static native NativeExecution.Admission admitValue(long handle, Revision execution);
    private static native NativeFollowing.Result
    followValue(long handle, NativeRegistry registry, Revision execution,
                NativeFollowing.Input input, NativeFollowing.PreparationLimits limits);
    private static native NativeExecution.Result executionValue(long handle);
    private static native NativeExecution.Result proposeValue(long handle, Observation observation,
                                                              double step);
    private static native NativeExecution.Result acknowledgeValue(long handle,
                                                                  NativeExecution.Receipt receipt);
    private static native NativeExecution.Result interruptValue(long handle);
    private static native NativeExecution.Result pendingValue(long handle);
    private static native NativeExecution.Samples
    samplePendingValue(long handle, long sequence, Revision source,
                       NativeExecution.SamplingLimits limits);
    private static native NativeEngagement.Build engagementValue(long handle,
                                                                 long maximumHandleBytes);
    private static native NativeStop.Build stoppedValue(long handle, long maximumHandleBytes);
    private static native void destroyValue(long handle);
}
