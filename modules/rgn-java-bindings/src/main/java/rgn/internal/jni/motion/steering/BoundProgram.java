// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.steering;

import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.jni.navigation.steering.BoundPhase;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRecipe;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.support.Status;

/** Public program over immutable native captures; no Java guard evaluator or movement authority. */
public final class BoundProgram implements SteeringProgram, NativeChoice.Binding {
    private final NativeChoice peer;
    private final Snapshot snapshot;
    private final Report report;
    private BoundProgram(NativeChoice peer, Snapshot snapshot, Report report) {
        this.peer = peer;
        this.snapshot = snapshot;
        this.report = report;
    }
    static BoundProgram adopt(NativeChoice peer, Snapshot snapshot) {
        return new BoundProgram(peer, snapshot, report(peer.report(), 0, 0));
    }
    private static Report report(NativeChoice.Report value, long usedWork, long captureBytes) {
        var stats = value.statistics();
        var guards = stats.guards();
        var program = stats.program();
        return new Report(value.status(), value.issue(), usedWork + stats.work(),
                          guards.map(NativeChoice.Memory::residentBytes).orElse(0L),
                          guards.map(NativeChoice.Memory::peakBytes).orElse(0L),
                          program.map(NativeChoice.Memory::residentBytes).orElse(0L),
                          program.map(NativeChoice.Memory::peakBytes).orElse(0L),
                          stats.conversionPeakBytes(),
                          guards.map(NativeChoice.Memory::quotaControlBytes).orElse(0L) +
                              program.map(NativeChoice.Memory::quotaControlBytes).orElse(0L),
                          stats.handleBytes(), captureBytes + stats.inputBytes(), captureBytes);
    }
    @Override
    public NativeChoice nativeChoice() {
        return peer;
    }
    @Override
    public Snapshot snapshot() {
        return snapshot;
    }
    @Override
    public Report report() {
        return report;
    }
    @Override
    public SteeringProgram share(long maximumWireBytes) {
        if (maximumWireBytes < 0)
            throw new IllegalArgumentException("Negative share limit");
        return BoundRecipe.call(() -> {
            var shared = peer.share(maximumWireBytes);
            if (shared.choice().isEmpty())
                throw new ExecutionException(shared.report().status(), null);
            boolean published = false;
            try {
                var result = new BoundProgram(shared.choice().orElseThrow(), snapshot, report);
                published = true;
                return result;
            } finally {
                if (!published)
                    shared.choice().orElseThrow().close();
            }
        });
    }
    @Override
    public Evaluation compose(Steering.Input input, ObservationSource source) {
        return compose(input, source, null);
    }
    @Override
    public Evaluation compose(Steering.Input input, ObservationSource source,
                              Steering.SpringSettings spring) {
        if (NativeRawQuery.ownerCallActive())
            return new Evaluation(BoundRecipe.reentrantEvaluation(), OptionalLong.empty(),
                                  Optional.empty());
        return BoundRecipe.call(
            () -> BoundSteeringRegistry.composeBuiltin(this, input, source, spring));
    }
    @Override
    public SteeringPhase.Preparation preparePhase(SteeringPhase.Request request,
                                                  SteeringPhase.Host host,
                                                  SteeringPhase.Boundary boundary) {
        Objects.requireNonNull(request);
        if (!(request.intent() instanceof SteeringPhase.Acquired))
            throw new IllegalArgumentException("A program requires acquired observations");
        return BoundPhase.prepare(request, host, boundary, this);
    }
    @Override
    public void close() {
        BoundRecipe.call(() -> {
            peer.close();
            return null;
        });
    }

    /** Setup bookkeeping only. Captured native recipes are never rebuilt from axes.
     * C choices: O(C) fixed handles/Java entries, O(1) sharing per append. Guard
     * parsing, validation and program construction run once in the native builder.
     * Inherited immutable recipe payload, VM and allocator metadata are separate.
     */
    public static final class Setup implements AutoCloseable {
        private record Entry(SteeringGuard guard, NativeChoice recipe, SteeringRecipe.Axes axes) {}
        private final Limits limits;
        private final Thread owner = Thread.currentThread();
        private final List<Entry> entries = new ArrayList<>();
        private long nodes, usedWork, captureBytes;
        private Status status = Status.READY;
        private Steering.Issue issue = Steering.Issue.NONE;
        private boolean fallback, sealed;
        public Setup(Limits limits) { this.limits = Objects.requireNonNull(limits); }
        private void thread() {
            if (Thread.currentThread() != owner)
                throw new ExecutionException(Status.WRONG_THREAD, null);
        }
        private void ready() {
            thread();
            if (sealed)
                throw new IllegalStateException("Steering program builder is closed");
        }
        private void fail(Status status, Steering.Issue issue) {
            if (this.status == Status.READY) {
                this.status = status;
                this.issue = issue;
            }
        }
        public Setup when(SteeringGuard guard, SteeringRecipe recipe) {
            Objects.requireNonNull(guard);
            append(guard, recipe);
            return this;
        }
        public Setup otherwise(SteeringRecipe recipe) {
            append(null, recipe);
            return this;
        }
        private void append(SteeringGuard guard, SteeringRecipe recipe) {
            BoundRecipe.call(() -> {
                ready();
                Objects.requireNonNull(recipe);
                if (fallback)
                    throw new IllegalStateException("Fallback already captured");
                if (status != Status.READY)
                    return null;
                if (entries.size() >= limits.maximumChoices() ||
                    (guard != null && (entries.size() >= limits.guards().maximumConditions() ||
                                       guard.nodes() > limits.guards().maximumNodes() - nodes ||
                                       guard.depth() > limits.guards().maximumDepth()))) {
                    fail(Status.MEMORY_LIMIT, Steering.Issue.TERM_LIMIT);
                    return null;
                }
                if (usedWork == limits.work()) {
                    fail(Status.WORK_LIMIT, Steering.Issue.NONE);
                    return null;
                }
                ++usedWork;
                var bound = BoundRecipe.value(recipe);
                var built = bound.nativeChoice().share(limits.maximumWireBytes() - captureBytes);
                if (built.choice().isEmpty()) {
                    fail(built.report().status(), built.report().issue());
                    return null;
                }
                var captured = built.choice().orElseThrow();
                try {
                    entries.add(new Entry(guard, captured, bound.axes()));
                } catch (RuntimeException | Error failure) {
                    captured.close();
                    throw failure;
                }
                captureBytes += built.report().statistics().handleBytes();
                if (guard == null)
                    fallback = true;
                else
                    nodes += guard.nodes();
                return null;
            });
        }
        private Build refusal(Status outcome, Steering.Issue detail) {
            return new Build(new Report(outcome, detail, usedWork, 0, 0, 0, 0, 0, 0, 0, captureBytes,
                                        captureBytes),
                             Optional.empty());
        }
        public Build build() {
            if (NativeRawQuery.ownerCallActive()) {
                ready();
                sealed = true;
                // Report the refusal through the build contract. Capture retirement
                // still requires an explicit close outside the active native call.
                return refusal(Status.REENTRANT, Steering.Issue.NONE);
            }
            return BoundRecipe.call(() -> {
                ready();
                sealed = true;
                if (!fallback)
                    fail(Status.INVALID, Steering.Issue.INVALID_INPUT);
                if (status != Status.READY)
                    return refusal(status, issue);
                var branches = new ArrayList<NativeChoice.Branch>(entries.size() - 1);
                var snapshots = new ArrayList<Branch>(entries.size() - 1);
                for (int i = 0; i + 1 < entries.size(); ++i) {
                    var entry = entries.get(i);
                    branches.add(new NativeChoice.Branch(entry.guard(), entry.recipe()));
                    snapshots.add(new Branch(entry.guard(), entry.axes()));
                }
                var last = entries.getLast();
                var snapshot = new Snapshot(snapshots, last.axes(), nodes);
                var g = limits.guards();
                var built = NativeChoice.program(
                    branches, last.recipe(),
                    new NativeChoice.ProgramLimits(
                        g.maximumConditions(), g.maximumNodes(), g.maximumDepth(),
                        limits.maximumGuardBytes(), limits.maximumChoices(), limits.maximumBytes(),
                        limits.maximumConversionBytes(), limits.work() - usedWork,
                        NativeRegistry.choiceControls().peerBytes(),
                        limits.maximumWireBytes() - captureBytes));
                boolean published = false;
                try {
                    var report = report(built.report(), usedWork, captureBytes);
                    var result = new Build(
                        report, built.choice().map(
                                    v -> (SteeringProgram) new BoundProgram(v, snapshot, report)));
                    if (result.program().isPresent())
                        release();
                    published = true;
                    return result;
                } finally {
                    if (!published)
                        built.choice().ifPresent(NativeChoice::close);
                }
            });
        }
        private void release() {
            while (!entries.isEmpty()) {
                entries.getLast().recipe().close();
                entries.removeLast();
            }
        }
        @Override
        public void close() {
            BoundRecipe.call(() -> {
                thread();
                sealed = true;
                release();
                return null;
            });
        }
    }
}
