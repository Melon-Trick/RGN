// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.steering;

import java.lang.foreign.MemorySegment;
import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.motion.steering.SteeringAlgorithm;
import rgn.navigation.configuration.NavigationSections.SteeringSettings;

/** Typed callback dispatch, with the same native work/scratch as the integrated modes. */
public final class NativeAlgorithms extends NativeCallback {
    private NativeAlgorithms() {}
    public record Definition(SteeringAlgorithm algorithm, SteeringAlgorithm.Validator validator) {
        public Definition { Objects.requireNonNull(algorithm); }
    }
    private static final class Context implements SteeringAlgorithm.Context, AutoCloseable {
        private final NativeQueryContext value;
        Context(long token) { value = NativeQueryContext.open(token); }
        @Override
        public long remainingWork() {
            return value.remainingWork();
        }
        @Override
        public boolean consume(long credits) {
            return value.consume(credits);
        }
        @Override
        public MemorySegment allocate(long bytes, long alignment) {
            return value.allocate(bytes, alignment);
        }
        @Override
        public void close() {
            value.close();
        }
    }
    private static SteeringAlgorithm.Settings settings(SteeringSettings source) {
        var v = source.settings();
        return new SteeringAlgorithm.Settings(
            v.maximumSpeed(), v.maximumAcceleration(), v.arrivalRadius(), v.slowingRadius(),
            source.maximumTerms(), source.scratchBytes(), v.fleeDistance(), v.prediction(),
            v.range(), v.tangentialSpeed(), v.facing(), source.composition().planeResponseTime(),
            source.composition().rendezvousResponseTime(), source.spring().orElse(null));
    }
    private static SteeringAlgorithm.Result calculate(Definition callback,
                                                      SteeringAlgorithm.Input input,
                                                      SteeringSettings settings, long token) {
        try (var context = new Context(token)) {
            return Objects.requireNonNull(
                callback.algorithm().calculate(input, settings(settings), context));
        }
    }
    private static SteeringAlgorithm.Validation validate(Definition callback,
                                                         SteeringAlgorithm.Input input,
                                                         SteeringSettings settings, long token) {
        try (var context = new Context(token)) {
            return Objects.requireNonNull(
                callback.validator().validate(input, settings(settings), context));
        }
    }
}
