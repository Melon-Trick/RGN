// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.runtime.steering.NativeSteeringRegistry;
import rgn.support.Status;

/** Owned, thread-confined native registry with integrated modes and explicit host extensions. */
public interface SteeringRegistry extends AutoCloseable {
    enum Axis { LINEAR, RADIAL, TANGENTIAL, ANGULAR, NORMAL, DRIVE }

    /** Custom native entries/keys and cumulative setup work. Wire and callback-read caps
     * are separate. Callback bytes count visited native layouts, not VM object sizes.
     * Integrated modes, upcall stubs, allocator overhead and host state are outside these caps. */
    record Limits(long maximumStrategies, long maximumKeyBytes, long work, long maximumWireBytes,
                  long maximumCallbackBytes) {
        public Limits {
            if (maximumStrategies < 0 || maximumStrategies > Integer.MAX_VALUE ||
                maximumKeyBytes < 0 || work < 0 || maximumWireBytes < 0 || maximumCallbackBytes < 0)
                throw new IllegalArgumentException("Invalid steering registry limits");
        }
    }

    /** Before-entry refusals retain the last native setup snapshot. wireBytes is this call only. */
    record Report(Status status, long strategies, long keyBytes, long work, long handleBytes,
                  long wireBytes) {}
    record Build(Report report, Optional<SteeringRegistry> registry) {}
    record Evaluation(Steering.ExtendedReport preference, Optional<Throwable> callbackFailure) {}

    /** A close/resource refusal retains ownership. It must not free still-live stubs. */
    final class RegistryException extends RuntimeException {
        private final Status status;
        public RegistryException(Status status) {
            super("Steering registry: " + status);
            this.status = Objects.requireNonNull(status);
        }
        public Status status() {
            return status;
        }
    }

    /** Load the RGN library through an existing product loader before constructing an owner. */
    static Build create(Limits limits) {
        return NativeSteeringRegistry.create(Objects.requireNonNull(limits));
    }

    default Report add(String key, Axis axis, SteeringAlgorithm algorithm) {
        return add(key, axis, algorithm, null);
    }
    Report add(String key, Axis axis, SteeringAlgorithm algorithm,
               SteeringAlgorithm.Validator validator);
    Report inspect();
    Evaluation evaluate(Steering.Input input, List<Steering.Term> terms,
                        Steering.SpringSettings spring);
    default Evaluation evaluate(Steering.Input input, List<Steering.Term> terms) {
        return evaluate(input, terms, null);
    }
    Evaluation compose(Steering.Input input, Steering.ExtendedComposition composition,
                       Steering.SpringSettings spring);
    default Evaluation compose(Steering.Input input, Steering.ExtendedComposition composition) {
        return compose(input, composition, null);
    }
    Evaluation compose(SteeringRecipe recipe, Steering.Input input,
                       Steering.ExtendedComposition observations, Steering.SpringSettings spring);
    default Evaluation compose(SteeringRecipe recipe, Steering.Input input,
                               Steering.ExtendedComposition observations) {
        return compose(recipe, input, observations, null);
    }
    SteeringProgram.Evaluation compose(SteeringProgram program, Steering.Input input,
                                       SteeringProgram.ObservationSource source,
                                       Steering.SpringSettings spring);
    default SteeringProgram.Evaluation compose(SteeringProgram program, Steering.Input input,
                                               SteeringProgram.ObservationSource source) {
        return compose(program, input, source, null);
    }
    @Override void close();
}
