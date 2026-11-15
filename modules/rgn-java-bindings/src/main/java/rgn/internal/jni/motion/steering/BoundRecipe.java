// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.steering;

import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.function.Supplier;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.jni.navigation.steering.BoundPhase;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringRegistry;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.support.Status;

/** Complete public recipe over a real native choice. Global factories switch with consumers. */
public final class BoundRecipe implements SteeringRecipe, NativeChoice.Binding {
    private final NativeChoice peer;
    private final Axes axes;
    private final Report report;
    private BoundRecipe(NativeChoice peer, Axes axes, Report report) {
        this.peer = peer;
        this.axes = axes;
        this.report = report;
    }
    static <T> T call(Supplier<T> action) {
        if (NativeRawQuery.ownerCallActive())
            throw new ExecutionException(Status.REENTRANT, null);
        try {
            return action.get();
        } catch (WrongThreadException failure) {
            throw new ExecutionException(Status.WRONG_THREAD, failure);
        }
    }
    static BoundRecipe value(SteeringRecipe recipe) {
        if (!(Objects.requireNonNull(recipe) instanceof BoundRecipe bound))
            throw new IllegalArgumentException("An RGN JNI steering recipe is required");
        bound.peer.checkOpen();
        return bound;
    }
    public static Build create(Limits limits, Axes axes, SteeringRegistry registry) {
        Objects.requireNonNull(limits);
        Objects.requireNonNull(axes);
        return call(() -> {
            var controls = NativeRegistry.choiceControls();
            var caps = new NativeChoice.RecipeLimits(
                limits.maximumKeyBytes(), limits.maximumBytes(), limits.maximumWireBytes(),
                limits.work(), controls.peerBytes(), limits.maximumWireBytes());
            var built =
                registry == null
                    ? NativeChoice.builtinRecipe(axes, caps)
                    : NativeChoice.recipe(axes, caps, BoundSteeringRegistry.nativeValue(registry));
            var report = report(built.report());
            boolean published = false;
            try {
                // Publish the native axes, without assuming Java input normalization.
                // One creation copy; no inspection grant or reconstructed owner.
                var result = new Build(
                    report, built.choice().map(v
                                               -> (SteeringRecipe) new BoundRecipe(
                                                   v, built.recipeAxes().orElseThrow(), report)));
                published = true;
                return result;
            } finally {
                if (!published)
                    built.choice().ifPresent(NativeChoice::close);
            }
        });
    }
    static BoundRecipe adopt(NativeChoice peer, Axes axes) {
        return new BoundRecipe(peer, axes, report(peer.report()));
    }
    private static Report report(NativeChoice.Report value) {
        var stats = value.statistics();
        var memory = stats.recipe();
        return new Report(value.status(), value.issue(), stats.work(), stats.keyBytes(),
                          memory.map(NativeChoice.Memory::residentBytes).orElse(0L),
                          memory.map(NativeChoice.Memory::peakBytes).orElse(0L),
                          memory.map(NativeChoice.Memory::quotaControlBytes).orElse(0L),
                          stats.handleBytes(), stats.inputBytes());
    }
    @Override
    public NativeChoice nativeChoice() {
        return peer;
    }
    @Override
    public Axes axes() {
        return axes;
    }
    @Override
    public Report report() {
        return report;
    }
    @Override
    public Steering.ExtendedReport compose(Steering.Input input,
                                           Steering.ExtendedComposition observations) {
        return compose(input, observations, null);
    }
    @Override
    public Steering.ExtendedReport compose(Steering.Input input,
                                           Steering.ExtendedComposition observations,
                                           Steering.SpringSettings spring) {
        if (NativeRawQuery.ownerCallActive())
            return reentrantEvaluation();
        return call(()
                        -> BoundSteeringRegistry.composeBuiltin(this, input, observations, spring)
                               .preference());
    }
    static Steering.ExtendedReport reentrantEvaluation() {
        var report =
            new Steering.Report(Status.REENTRANT, Steering.Issue.NONE, Optional.empty(),
                                Optional.empty(), Optional.empty(), Optional.empty(), 0, 0, 0, 0);
        return new Steering.ExtendedReport(report, false, OptionalDouble.empty());
    }
    @Override
    public SteeringPhase.Preparation preparePhase(SteeringPhase.Request request,
                                                  SteeringPhase.Host host) {
        return preparePhase(request, host, null);
    }
    @Override
    public SteeringPhase.Preparation preparePhase(SteeringPhase.Request request,
                                                  SteeringPhase.Host host,
                                                  SteeringPhase.Boundary boundary) {
        return BoundPhase.prepare(request, host, boundary, this);
    }
    @Override
    public void close() {
        call(() -> {
            peer.close();
            return null;
        });
    }
}
