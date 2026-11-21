// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.smoothing;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.support.Revision;
import rgn.support.Status;

/** Options for native smoothing of a prepared Ground or Volume plan. */
public final class PlanSmoothing {
    private PlanSmoothing() {}

    public enum Strategy {
        GREEDY_SHORTCUT, CATMULL_ROM, GRADIENT_DESCENT, HOST, NATURAL_CUBIC, CUBIC_B_SPLINE,
        ADAPTIVE_OPTIMAL, ADAPTIVE_COMFORT, ADAPTIVE_BALANCED, GROUND_FUNNEL
    }

    /**
     * Natural spline in existing physical time. Free interior knots may move; protected states
     * stay fixed. Displacement is in length, acceleration residual in length/time squared.
     * A refused reshape preserves the input; a later pass may change the C2 property.
     */
    public record Natural(double maximumDisplacement, double maximumAccelerationError) {}

    public record Gradient(double fidelityWeight, double step, double maximumDisplacement,
                           double convergenceDistance, long maximumIterations) {}

    public record Limits(long maximumPasses, long maximumConfigurationBytes, long maximumAttempts,
                         long maximumSpan, long maximumModels, long maximumFixedJunctions,
                         long maximumScratchBytes, long maximumOutputBytes) {
        public Limits {
            if (maximumPasses < 0 || maximumConfigurationBytes < 0 || maximumAttempts < 0 ||
                maximumSpan < 0 || maximumModels < 0 || maximumFixedJunctions < 0 ||
                maximumScratchBytes < 0 || maximumOutputBytes < 0) {
                throw new IllegalArgumentException("Smoothing limits must be nonnegative");
            }
        }
    }

    /** Fixed parameters; the profile subchain owns the ordered selection separately. */
    public record
        Parameters(Limits limits, Optional<Gradient> gradient, Optional<Natural> natural) {
        public Parameters {
            Objects.requireNonNull(limits);
            Objects.requireNonNull(gradient);
            Objects.requireNonNull(natural);
        }
    }

    public record Settings(List<Strategy> strategies, Limits limits, Optional<Gradient> gradient,
                           Optional<Natural> natural) {
        public Settings(List<Strategy> strategies, Limits limits, Optional<Gradient> gradient) {
            this(strategies, limits, gradient, Optional.empty());
        }
        public Settings {
            Objects.requireNonNull(limits);
            Objects.requireNonNull(gradient);
            Objects.requireNonNull(natural);
            if (strategies.size() > limits.maximumPasses() ||
                strategies.size() > limits.maximumConfigurationBytes() / Integer.BYTES) {
                throw inputLimit();
            }
            strategies = List.copyOf(strategies);
        }
        public Parameters parameters() {
            return new Parameters(limits, gradient, natural);
        }
    }

    /** Model phases are zero-based. A boundary index is the phase following a protected junction. */
    public record
        Input(Revision sequence, Revision permissions, Revision output, List<Long> modelPhases,
              List<Long> fixedJunctions, boolean allowReshape, long work, long maximumInputBytes) {
        public Input {
            Objects.requireNonNull(sequence);
            Objects.requireNonNull(permissions);
            Objects.requireNonNull(output);
            if (work < 0 || maximumInputBytes < 0) {
                throw new IllegalArgumentException("Smoothing grants must be nonnegative");
            }
            if (!withinInputBytes(modelPhases.size(), fixedJunctions.size(), maximumInputBytes)) {
                throw inputLimit();
            }
            modelPhases = List.copyOf(modelPhases);
            fixedJunctions = List.copyOf(fixedJunctions);
        }
    }

    /** Immutable native values. Conversion-only configuration byte caps are not native settings. */
    public record Configuration(List<String> strategies, long maximumPasses, long maximumAttempts,
                                long maximumSpan, long maximumModels, long maximumFixedJunctions,
                                long scratchBytes, long outputBytes,
                                Optional<PlanSmoothing.Gradient> gradient,
                                Optional<PlanSmoothing.Natural> natural) {
        public Configuration(List<String> strategies, long maximumPasses, long maximumAttempts,
                             long maximumSpan, long maximumModels, long maximumFixedJunctions,
                             long scratchBytes, long outputBytes,
                             Optional<PlanSmoothing.Gradient> gradient) {
            this(strategies, maximumPasses, maximumAttempts, maximumSpan, maximumModels,
                 maximumFixedJunctions, scratchBytes, outputBytes, gradient, Optional.empty());
        }
        public Configuration {
            strategies = List.copyOf(strategies);
            Objects.requireNonNull(gradient);
            Objects.requireNonNull(natural);
        }
    }
    public record
        Report(Status status, boolean committed, boolean changed, long work, long attempts,
               long completedPasses, long peakScratchBytes, long outputBytes) {}

    private static boolean withinInputBytes(int models, int junctions, long bytes) {
        return ((long)models + junctions) * Long.BYTES <= bytes;
    }

    private static PlanningException inputLimit() {
        return new PlanningException(new NavigationPlan.Report(Status.MEMORY_LIMIT, 0, 0, 0, 0),
                                     null);
    }
}
