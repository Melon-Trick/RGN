// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.plan;

import java.util.Objects;
import java.util.Optional;
import java.util.function.Supplier;
import rgn.internal.jni.motion.smoothing.SmoothingValues;
import rgn.internal.jni.motion.smoothing.BoundSmoothingRegistry;
import rgn.internal.jni.motion.steering.BoundSteeringRegistry;
import rgn.internal.jni.navigation.execution.BoundExecution;
import rgn.internal.jni.navigation.execution.ExecutionValues;
import rgn.internal.jni.navigation.following.NativeFollowing;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.motion.following.PathFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.SmoothingPass;
import rgn.motion.smoothing.SmoothingRegistry;
import rgn.movement.MovementPhase;
import rgn.movement.preparation.MovementPreparation;
import rgn.navigation.NavigationFrame;
import rgn.navigation.NavigationPlan;
import rgn.navigation.context.NavigationSourceComposition.Statistics;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;
import rgn.support.Status;

/** Public static/regional plan over its original native owner and execution grant. */
public final class BoundPlan implements NavigationPlan {
    private final NativePlan peer;
    private final BoundExecution execution;
    private final Optional<MovementPreparation.Report> preparation;
    private final boolean directThreadFailure;
    // Copied preparation facts remain readable after native sequence transfer.
    // They are not authority state and never decide admission/receipts/closure.
    private long sequencePhases;
    private double sequenceCost;
    private double sequenceDuration;
    private Throwable preparationFailure;
    private BoundPlan(NativePlan peer, Optional<MovementPreparation.Report> preparation,
                      boolean directThreadFailure) {
        this.peer = peer;
        this.preparation = preparation;
        this.directThreadFailure = directThreadFailure;
        execution = BoundExecution.view(peer);
    }
    public static BoundPlan adopt(NativePlan peer) { return adopt(peer, Optional.empty(), false); }
    public static BoundPlan adoptBuild(NativePlan.Build built, boolean standalone) {
        var report = built.report();
        if (built.plan().isEmpty())
            throw new PlanningException(new Report(report.status(), report.work(), 0, 0, 0),
                                        report.failure().orElse(null));
        var plan = built.plan().orElseThrow();
        boolean published = false;
        try {
            var value = standalone ? adoptStandalone(plan) : adopt(plan);
            published = true;
            return value;
        } finally {
            if (!published)
                plan.close();
        }
    }
    /** Direct Ground/Volume plan factories expose the owner-thread exception to callers. */
    public static BoundPlan adoptStandalone(NativePlan peer) {
        return adopt(peer, Optional.empty(), true);
    }
    public static BoundPlan adopt(NativePlan peer, MovementPreparation.Report preparation) {
        return adopt(peer, Optional.of(Objects.requireNonNull(preparation)), false);
    }
    private static BoundPlan adopt(NativePlan peer,
                                   Optional<MovementPreparation.Report> preparation,
                                   boolean directThreadFailure) {
        Objects.requireNonNull(peer).checkOpen();
        if (peer.execution().execution().isPresent())
            throw new IllegalStateException(
                "Adopt a plan before transferring its preparation facts");
        return new BoundPlan(peer, preparation, directThreadFailure);
    }
    public static NativePlan nativeValue(NavigationPlan value) {
        if (!(Objects.requireNonNull(value) instanceof BoundPlan plan))
            throw new IllegalArgumentException("An RGN JNI navigation plan is required");
        plan.peer.checkOpen();
        return plan.peer;
    }
    private <T> T call(Supplier<T> operation) {
        if (NativeRawQuery.ownerCallActive())
            throw new PlanningException(new Report(Status.REENTRANT, 0, 0, 0, 0), null);
        try {
            return operation.get();
        } catch (WrongThreadException failure) {
            if (directThreadFailure)
                throw failure;
            throw new PlanningException(new Report(Status.WRONG_THREAD, 0, 0, 0, 0), failure);
        }
    }
    private Report report(NativePlan.Report value) {
        if (value.failure().isPresent())
            throw new PlanningException(facts(value), value.failure().orElseThrow());
        var current = peer.sequence();
        if (current.isPresent()) {
            var prepared = current.orElseThrow();
            rememberSequence(prepared.phases(), prepared.cost(), prepared.duration());
        } else if (value.snapshot().map(v -> v.phase() != NativePlan.Phase.READY)
                       .orElse(value.status() != Status.READY)) {
            rememberSequence(0, 0, 0);
        }
        return facts(value);
    }
    private Report facts(NativePlan.Report value) { return facts(value, value.status()); }
    private Report facts(NativePlan.Report value, Status status) {
        return new Report(status, value.work(), sequencePhases, sequenceCost, sequenceDuration,
                          value.snapshot().flatMap(NativePlan.Snapshot::partialRoute),
                          value.snapshot().map(v -> v.search().incompleteCoverage()).orElse(false));
    }
    private void rememberSequence(long phases, double cost, double duration) {
        sequencePhases = phases;
        sequenceCost = cost;
        sequenceDuration = duration;
    }
    private void prepared() {
        var current = peer.sequence().orElseThrow(
            () -> new IllegalStateException("A prepared, untransferred RGN plan is required"));
        rememberSequence(current.phases(), current.cost(), current.duration());
    }
    private void untransferred() {
        if (peer.execution().execution().isPresent())
            throw new IllegalStateException("RGN plan has transferred to execution");
    }
    @Override
    public Optional<Statistics> sourceComposition() {
        return call(peer::composition);
    }
    @Override
    public Optional<MovementPreparation.Report> preparation() {
        return call(() -> {
            peer.checkOpen();
            // Copied immutable preparation facts, independent of live validation
            // and retained across the one-time transfer into execution.
            return preparation;
        });
    }
    @Override
    public Report report() {
        return call(() -> {
            var value = peer.publicReport(sequencePhases, sequenceCost, sequenceDuration);
            rememberSequence(value.phases(), value.cost(), value.duration());
            return value;
        });
    }
    @Override
    public Report advance(long maximumExpansions) {
        return call(() -> {
            untransferred();
            return afterAdvance(peer.advance(maximumExpansions));
        });
    }
    @Override
    public NavigationFrame.Result<Report> advanceFrame(NavigationFrame.Limits limits) {
        return call(() -> {
            untransferred();
            var result = peer.advanceFrame(limits);
            return new NavigationFrame.Result<>(afterAdvance(result.report()), result.frame());
        });
    }
    private Report afterAdvance(NativePlan.Report value) {
        if (value.snapshot().map(NativePlan.Snapshot::phase).orElse(null) ==
            NativePlan.Phase.FAILED) {
            // One reference per plan preserves the terminal callback cause
            // across JNI invocations. O(1) state, excluding host throwable storage.
            if (preparationFailure == null)
                preparationFailure = value.failure().orElse(null);
            if (preparationFailure != null)
                throw new PlanningException(facts(value, Status.CALLBACK_FAILURE),
                                            preparationFailure);
        }
        return report(value);
    }
    @Override
    public Report cancel() {
        return call(() -> {
            untransferred();
            return report(peer.cancel());
        });
    }
    @Override
    public Optional<Revision> smoothingRevision() {
        return call(() -> peer.sequence().map(NativePlan.Sequence::revision));
    }
    @Override
    public PlanSmoothing.Report smooth(PlanSmoothing.Input input) {
        return call(() -> SmoothingValues.report(peer.smooth(input)));
    }
    @Override
    public PlanSmoothing.Report smooth(PlanSmoothing.Input input, SmoothingPass.Strategy host) {
        return call(()
                        -> directThreadFailure ? SmoothingValues.standalone(
                                                     host, strategy -> peer.smooth(input, strategy))
                                               : SmoothingValues.report(peer.smooth(input, host)));
    }
    @Override
    public PlanSmoothing.Report smoothWithRegistry(PlanSmoothing.Input input,
                                                   SmoothingRegistry registry) {
        return BoundSmoothingRegistry.withRegistry(
            registry, owner -> call(() -> SmoothingValues.report(peer.smooth(owner, input))));
    }
    @Override
    public MovementExecution admit(Revision revision) {
        return call(() -> {
            prepared();
            var result = peer.admit(revision);
            if (result.status() != Status.READY || !result.committed())
                throw new MovementExecution.ExecutionException(result.status(),
                                                               result.failure().orElse(null));
            if (result.failure().isPresent())
                throw new MovementExecution.ExecutionException(Status.CALLBACK_FAILURE,
                                                               result.failure().orElseThrow());
            return execution;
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
            prepared();
            var input = new NativeFollowing.Input(request.permissions(), request.policy(),
                                                  request.programSource());
            var limits = new NativeFollowing.PreparationLimits(
                request.work(), request.maximumPermissionBytes(), request.maximumWireBytes());
            var result = request.registry().isPresent()
                             ? peer.follow(BoundSteeringRegistry.nativeValue(
                                               request.registry().orElseThrow()),
                                           request.execution(), input, limits)
                             : peer.follow(request.execution(), input, limits);
            return ExecutionValues.following(result, execution);
        });
    }
    @Override
    public Optional<MovementPhase> phase(long index) {
        return call(() -> peer.phase(index).map(v -> v.candidate().phase()));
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
