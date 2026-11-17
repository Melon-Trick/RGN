// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.steering;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringRecipe.Axes;
import rgn.movement.Observation;
import rgn.movement.MovementDescription;
import rgn.movement.SampledMovement;
import rgn.navigation.configuration.NavigationSections.SteeringSettings;
import rgn.support.QueryContext;
import rgn.support.Revision;

/** Borrowed synchronous requests; selection, binding and calculations remain native. */
public final class NativeInputs {
    private NativeInputs() {}
    /** Model data resolved under the existing execution grant, without a Java model peer. */
    public sealed interface Model permits DeclaredModel, SampledModel, ConfiguredModel {}
    public record DeclaredModel(Revision revision, MovementDescription description,
                                long maximumBytes) implements Model {
        public DeclaredModel {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(description);
            if (maximumBytes < 0)
                throw new IllegalArgumentException("Negative model cap");
        }
    }
    public record SampledModel(SampledMovement trace, long maximumBytes) implements Model {
        public SampledModel {
            Objects.requireNonNull(trace);
            if (maximumBytes < 0)
                throw new IllegalArgumentException("Negative model cap");
        }
    }
    public record ConfiguredModel(String key, long maximumKeyBytes) implements Model {
        public ConfiguredModel {
            Objects.requireNonNull(key);
            if (maximumKeyBytes < 0)
                throw new IllegalArgumentException("Negative movement key cap");
        }
    }
    public sealed interface Request permits Composition, BoundComposition, Table, Dynamic, Selected,
        Guarded, Acquired {}
    public record Composition(Steering.ExtendedComposition value) implements Request {
        public Composition { Objects.requireNonNull(value); }
    }
    /** Bind observations to this actual recipe for one attempt, without replacing a profile choice. */
    public record BoundComposition(NativeChoice recipe, Steering.ExtendedComposition value)
        implements Request {
        public BoundComposition {
            Objects.requireNonNull(recipe);
            Objects.requireNonNull(value);
        }
    }
    /** Size and only the selected entry are read. Keep the table stable through the call. */
    public record Table(List<Steering.ExtendedComposition> values) implements Request {
        public Table { Objects.requireNonNull(values); }
    }
    public record Dynamic(long choices, Source source) implements Request {
        public Dynamic {
            if (choices < 0)
                throw new IllegalArgumentException("Negative choice count");
            Objects.requireNonNull(source);
        }
    }
    /** Public standalone source; selection and metadata scope stay native. */
    public record Acquired(SteeringProgram.ObservationSource source, SteeringGuard.Target guardTarget)
        implements Request {
        public Acquired(SteeringProgram.ObservationSource source) { this(source, null); }
        public Acquired { Objects.requireNonNull(source); }
    }
    public record Selected(Steering.Selection value) implements Request {
        public Selected { Objects.requireNonNull(value); }
    }
    public record Guarded(SteeringGuard.Selection value) implements Request {
        public Guarded { Objects.requireNonNull(value); }
    }
    /** Conversion and callback payload caps; fixed controls and host/VM payloads are separate. */
    public record
        Limits(long maximumEntries, long maximumKeyBytes, long maximumBytes,
               long maximumSourceBytes, long maximumInputBytes, boolean deriveCompositionSettings,
               boolean fixedPlaneResponse, boolean fixedRendezvousResponse) {
        public Limits(long maximumEntries, long maximumKeyBytes, long maximumBytes,
                      long maximumSourceBytes) {
            this(maximumEntries, maximumKeyBytes, maximumBytes, maximumSourceBytes, Long.MAX_VALUE,
                 false, false, false);
        }
        public Limits(long maximumEntries, long maximumKeyBytes, long maximumBytes,
                      long maximumSourceBytes, long maximumInputBytes) {
            this(maximumEntries, maximumKeyBytes, maximumBytes, maximumSourceBytes,
                 maximumInputBytes, false, false, false);
        }
        public Limits {
            if (maximumEntries < 0 || maximumKeyBytes < 0 || maximumBytes < 0 ||
                maximumSourceBytes < 0 || maximumInputBytes < 0)
                throw new IllegalArgumentException("Negative steering input limit");
        }
    }
    public record Query(Observation observed, Steering.Epoch epoch, double duration, long branch,
                        Axes recipe, SteeringSettings settings) {}
    public record
        Response(NativeRegistry.Detail detail, Optional<Steering.ExtendedComposition> composition,
                 long body, Revision source, long version, Steering.Epoch epoch) {
        public Response {
            Objects.requireNonNull(detail);
            Objects.requireNonNull(composition);
            Objects.requireNonNull(source);
            Objects.requireNonNull(epoch);
        }
    }
    @FunctionalInterface
    public interface Source {
        Response acquire(Query query, QueryContext context);
    }
}
