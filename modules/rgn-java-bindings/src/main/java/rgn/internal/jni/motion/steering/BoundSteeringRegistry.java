// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.steering;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringAlgorithm;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRegistry;
import rgn.navigation.configuration.NavigationSections;
import rgn.support.Status;

/** Public registry operations over one actual native registry. Factory cutover is separate. */
public final class BoundSteeringRegistry implements SteeringRegistry {
    private final NativeRegistry peer;
    private BoundSteeringRegistry(NativeRegistry peer) { this.peer = peer; }

    public static Build create(Limits limits) {
        Objects.requireNonNull(limits);
        if (NativeRawQuery.ownerCallActive())
            return refused(Status.REENTRANT);
        var controls = NativeRegistry.controls();
        if (limits.maximumWireBytes() < controls.setupBytes())
            return refused(Status.MEMORY_LIMIT);
        long retainedBytes;
        try {
            // E entries and K total UTF-8 key bytes: O(1) checked preflight.
            // The native add path debits this same fixed cost per entry plus
            // its actual key bytes. Map/allocator metadata and VM/host storage
            // remain separate from this logical retained-payload envelope.
            retainedBytes =
                Math.addExact(Math.multiplyExact(limits.maximumStrategies(), controls.entryBytes()),
                              limits.maximumKeyBytes());
        } catch (ArithmeticException overflow) {
            return refused(Status.MEMORY_LIMIT);
        }
        var built = NativeRegistry.create(new NativeRegistry.Setup(
            limits.maximumStrategies(), limits.maximumKeyBytes(), retainedBytes,
            limits.maximumWireBytes(), limits.maximumCallbackBytes(), limits.work(),
            controls.peerBytes()));
        boolean published = false;
        try {
            var value = built.report();
            var facts = new Report(value.status(), value.strategies(), value.keyBytes(),
                                   value.work(), value.handleBytes(), controls.setupBytes());
            var result =
                new Build(facts, built.registry().map(peer -> (SteeringRegistry)adopt(peer)));
            published = true;
            return result;
        } finally {
            if (!published)
                built.registry().ifPresent(NativeRegistry::close);
        }
    }
    private static Build refused(Status status) {
        return new Build(new Report(status, 0, 0, 0, 0, 0), Optional.empty());
    }

    /** Adopt the existing owner, with no share, setup grant or callback copy. */
    public static BoundSteeringRegistry adopt(NativeRegistry peer) {
        Objects.requireNonNull(peer).checkOpen();
        reentrant();
        return new BoundSteeringRegistry(peer);
    }
    private static void reentrant() {
        if (NativeRawQuery.ownerCallActive())
            throw new RegistryException(Status.REENTRANT);
    }
    public static NativeRegistry nativeValue(SteeringRegistry value) {
        var nativeRegistry = borrowRegistry(value);
        reentrant();
        return nativeRegistry;
    }
    /** Borrow during an owner's callback for immediate native capture. */
    public static NativeRegistry borrowRegistry(SteeringRegistry value) {
        if (!(Objects.requireNonNull(value) instanceof BoundSteeringRegistry bound))
            throw new IllegalArgumentException("An RGN JNI steering registry is required");
        try {
            bound.peer.checkOpen();
        } catch (WrongThreadException failure) {
            throw new RegistryException(Status.WRONG_THREAD);
        }
        return bound.peer;
    }
    private static Report report(NativeRegistry.Report value) {
        return new Report(value.status(), value.strategies(), value.keyBytes(), value.work(),
                          value.handleBytes(), value.conversionPeakBytes());
    }
    @Override
    public Report add(String key, Axis axis, SteeringAlgorithm algorithm,
                      SteeringAlgorithm.Validator validator) {
        return report(nativeValue(this).add(key, axis, algorithm, validator));
    }
    @Override
    public Report inspect() {
        return report(nativeValue(this).inspect());
    }

    private static NativeRegistry.Input input(Steering.Input input, Steering.SpringSettings spring,
                                              boolean observationSettings) {
        Objects.requireNonNull(input);
        var limits = Objects.requireNonNull(input.limits());
        // No observed plane/rendezvous response exists for a term list. Composition
        // responses are read from the selected observation in C++, without eager acquisition.
        var settings = new NavigationSections.SteeringSettings(
            input.settings(), limits.maximumTerms(), limits.maximumScratchBytes(),
            new Steering.CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty()),
            Optional.ofNullable(spring));
        return new NativeRegistry.Input(
            input.observed(), input.interval(), Optional.ofNullable(input.epoch()), settings,
            Optional.of(Objects.requireNonNull(input.configuration())), observationSettings,
            input.guardTarget());
    }
    private static NativeRegistry.Limits limits(Steering.Input input, boolean program) {
        var limits = Objects.requireNonNull(input.limits());
        // The immutable program's choices were bounded at creation. Public per-call
        // maximumTerms bounds the selected native composition, not unrelated branches.
        // No table is copied; work/input/PMR still bound selection and conversion.
        return new NativeRegistry.Limits(program ? Long.MAX_VALUE : limits.maximumTerms(),
                                         limits.maximumKeyBytes(), limits.maximumConversionBytes(),
                                         limits.maximumScratchBytes(), limits.work(),
                                         limits.maximumWireBytes());
    }
    private static Steering.ExtendedReport preference(NativeRegistry.Evaluation value) {
        var report = new Steering.Report(value.status(), value.issue(), value.velocity(),
                                         value.angularVelocity(), value.configuration(),
                                         value.epoch(), value.work(), value.inputBytes(),
                                         value.conversionPeakBytes(), value.scratchPeakBytes());
        return new Steering.ExtendedReport(report, value.passiveTranslation(),
                                           value.terminalSpeedLimit());
    }
    private static Evaluation evaluation(NativeRegistry.Evaluation value) {
        return new Evaluation(preference(value), value.failure());
    }
    @Override
    public Evaluation evaluate(Steering.Input input, List<Steering.Term> terms,
                               Steering.SpringSettings spring) {
        return evaluation(nativeValue(this).evaluate(
            input(input, spring, false), Objects.requireNonNull(terms), limits(input, false)));
    }
    @Override
    public Evaluation compose(Steering.Input input, Steering.ExtendedComposition value,
                              Steering.SpringSettings spring) {
        return evaluation(nativeValue(this).compose(
            input(input, spring, true), Objects.requireNonNull(value), limits(input, false)));
    }
    @Override
    public Evaluation compose(SteeringRecipe recipe, Steering.Input input,
                              Steering.ExtendedComposition value, Steering.SpringSettings spring) {
        return evaluation(
            nativeValue(this).compose(NativeChoice.nativeValue(recipe), input(input, spring, true),
                                      Objects.requireNonNull(value), limits(input, false)));
    }
    @Override
    public SteeringProgram.Evaluation compose(SteeringProgram program, Steering.Input input,
                                              SteeringProgram.ObservationSource source,
                                              Steering.SpringSettings spring) {
        var value = nativeValue(this).compose(
            NativeChoice.nativeValue(program), input(input, spring, true),
            Objects.requireNonNull(source), limits(input, true), input.limits().maximumWireBytes());
        return new SteeringProgram.Evaluation(preference(value), value.branch(), value.failure());
    }
    @Override
    public void close() {
        reentrant();
        try {
            peer.close();
        } catch (WrongThreadException failure) {
            throw new RegistryException(Status.WRONG_THREAD);
        }
    }
    public static Evaluation composeBuiltin(SteeringRecipe recipe, Steering.Input input,
                                            Steering.ExtendedComposition value,
                                            Steering.SpringSettings spring) {
        reentrant();
        return evaluation(NativeRegistry.composeBuiltin(
            NativeChoice.nativeValue(recipe), input(input, spring, true),
            Objects.requireNonNull(value), null, limits(input, false), 0));
    }
    public static SteeringProgram.Evaluation
    composeBuiltin(SteeringProgram program, Steering.Input input,
                   SteeringProgram.ObservationSource source, Steering.SpringSettings spring) {
        reentrant();
        var value = NativeRegistry.composeBuiltin(
            NativeChoice.nativeValue(program), input(input, spring, true), null,
            Objects.requireNonNull(source), limits(input, true), input.limits().maximumWireBytes());
        return new SteeringProgram.Evaluation(preference(value), value.branch(), value.failure());
    }
}
