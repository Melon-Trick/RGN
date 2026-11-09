// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Revision;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSmoothingInput;
import rgn.internal.ffm.RgnSmoothingReport;
import rgn.internal.ffm.RgnSmoothingSettings;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** Options for native smoothing of a prepared Ground or Volume plan. */
public final class PlanSmoothing {
    private PlanSmoothing() {}

    public enum Strategy {
        GREEDY_SHORTCUT(RgnNative.rgnSmoothGreedyShortcut()),
        CATMULL_ROM(RgnNative.rgnSmoothCatmullRom()),
        GRADIENT_DESCENT(RgnNative.rgnSmoothGradientDescent()),
        HOST(RgnNative.rgnSmoothHost()),
        NATURAL_CUBIC(RgnNative.rgnSmoothNaturalCubic());

        private final int wire;
        Strategy(int wire) {
            this.wire = wire;
        }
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
        long maximumSpan, long maximumModels, long maximumFixedJunctions, long maximumScratchBytes,
        long maximumOutputBytes) {
        public Limits {
            if (maximumPasses < 0 || maximumConfigurationBytes < 0 || maximumAttempts < 0
                || maximumSpan < 0 || maximumModels < 0 || maximumFixedJunctions < 0
                || maximumScratchBytes < 0 || maximumOutputBytes < 0) {
                throw new IllegalArgumentException("Smoothing limits must be nonnegative");
            }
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
            if (strategies.size() > limits.maximumPasses()
                || strategies.size() > limits.maximumConfigurationBytes() / JAVA_INT.byteSize()) {
                throw GroundPlanner.inputLimit();
            }
            strategies = List.copyOf(strategies);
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
                throw GroundPlanner.inputLimit();
            }
            modelPhases = List.copyOf(modelPhases);
            fixedJunctions = List.copyOf(fixedJunctions);
        }
    }

    public record Report(Status status, boolean committed, boolean changed, long work,
        long attempts, long completedPasses, long peakScratchBytes, long outputBytes) {}

    static MemorySegment write(SegmentAllocator call, Settings settings) {
        var wire = RgnSmoothingSettings.allocate(call);
        var count = settings.strategies().size();
        // K IDs are serialized once in O(K) time and temporary wire bytes.
        // Native key copies have their own preflight against the same cap.
        if (count != 0) {
            var ids = call.allocate(JAVA_INT, count);
            for (int i = 0; i < count; i++) {
                ids.setAtIndex(JAVA_INT, i, settings.strategies().get(i).wire);
            }
            RgnSmoothingSettings.strategies(wire, ids);
        }
        RgnSmoothingSettings.strategyCount(wire, count);
        var limits = settings.limits();
        RgnSmoothingSettings.maximumPasses(wire, limits.maximumPasses());
        RgnSmoothingSettings.maximumConfigurationBytes(wire, limits.maximumConfigurationBytes());
        RgnSmoothingSettings.maximumAttempts(wire, limits.maximumAttempts());
        RgnSmoothingSettings.maximumSpan(wire, limits.maximumSpan());
        RgnSmoothingSettings.maximumModels(wire, limits.maximumModels());
        RgnSmoothingSettings.maximumFixedJunctions(wire, limits.maximumFixedJunctions());
        RgnSmoothingSettings.maximumScratchBytes(wire, limits.maximumScratchBytes());
        RgnSmoothingSettings.maximumOutputBytes(wire, limits.maximumOutputBytes());
        settings.gradient().ifPresent(gradient -> {
            if (gradient.maximumIterations() < 0) {
                throw new IllegalArgumentException("Negative smoothing iteration limit");
            }
            RgnSmoothingSettings.hasGradient(wire, 1);
            RgnSmoothingSettings.gradientFidelity(wire, gradient.fidelityWeight());
            RgnSmoothingSettings.gradientStep(wire, gradient.step());
            RgnSmoothingSettings.maximumDisplacement(wire, gradient.maximumDisplacement());
            RgnSmoothingSettings.convergenceDistance(wire, gradient.convergenceDistance());
            RgnSmoothingSettings.maximumGradientIterations(wire, gradient.maximumIterations());
        });
        settings.natural().ifPresent(natural -> {
            RgnSmoothingSettings.hasNatural(wire, 1);
            RgnSmoothingSettings.naturalMaximumDisplacement(wire, natural.maximumDisplacement());
            RgnSmoothingSettings.maximumAccelerationError(wire, natural.maximumAccelerationError());
        });
        return wire;
    }

    static MemorySegment write(Arena call, Input input) {
        var wire = RgnSmoothingInput.allocate(call);
        GroundWire.write(RgnSmoothingInput.sequence(wire), input.sequence());
        GroundWire.write(RgnSmoothingInput.permissions(wire), input.permissions());
        GroundWire.write(RgnSmoothingInput.output(wire), input.output());
        RgnSmoothingInput.modelPhases(wire, indices(call, input.modelPhases()));
        RgnSmoothingInput.fixedJunctions(wire, indices(call, input.fixedJunctions()));
        RgnSmoothingInput.modelCount(wire, input.modelPhases().size());
        RgnSmoothingInput.junctionCount(wire, input.fixedJunctions().size());
        RgnSmoothingInput.allowReshape(wire, input.allowReshape() ? 1 : 0);
        RgnSmoothingInput.work(wire, input.work());
        RgnSmoothingInput.maximumInputBytes(wire, input.maximumInputBytes());
        return wire;
    }

    private static boolean withinInputBytes(int models, int junctions, long bytes) {
        return ((long) models + junctions) * JAVA_LONG.byteSize() <= bytes;
    }

    private static MemorySegment indices(Arena call, List<Long> values) {
        if (values.isEmpty()) {
            return MemorySegment.NULL;
        }
        var output = call.allocate(JAVA_LONG, values.size());
        // O(N) time and borrowed wire bytes for N ordinals. Native resolves
        // model ownership and checks the boundaries under its own input cap.
        for (int i = 0; i < values.size(); i++) {
            output.setAtIndex(JAVA_LONG, i, values.get(i));
        }
        return output;
    }

    static Report read(Status status, MemorySegment wire) {
        return new Report(status, RgnSmoothingReport.committed(wire) != 0,
            RgnSmoothingReport.changed(wire) != 0, RgnSmoothingReport.work(wire),
            RgnSmoothingReport.attempts(wire), RgnSmoothingReport.completedPasses(wire),
            RgnSmoothingReport.peakScratchBytes(wire), RgnSmoothingReport.outputBytes(wire));
    }
}
