// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.smoothing;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import java.util.List;
import java.util.Optional;
import rgn.internal.ffm.RgnNavigationSmoothingInfo;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSmoothingCallback;
import rgn.internal.ffm.RgnSmoothingInput;
import rgn.internal.ffm.RgnSmoothingReport;
import rgn.internal.ffm.RgnSmoothingSettings;
import rgn.internal.transport.CallbackStatus;
import rgn.internal.transport.GeometryWire;
import rgn.motion.smoothing.PlanSmoothing.Input;
import rgn.motion.smoothing.PlanSmoothing.Report;
import rgn.motion.smoothing.PlanSmoothing.Settings;
import rgn.motion.smoothing.PlanSmoothing.Parameters;
import rgn.motion.smoothing.PlanSmoothing.Strategy;
import rgn.motion.smoothing.SmoothingPass;
import rgn.support.Status;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** Internal smoothing encoding and synchronous borrow factory. */
public final class SmoothingWire {
    private SmoothingWire() {}

    public static int strategy(Strategy value) {
        return switch (value) {
            case GREEDY_SHORTCUT -> RgnNative.rgnSmoothGreedyShortcut();
            case CATMULL_ROM -> RgnNative.rgnSmoothCatmullRom();
            case GRADIENT_DESCENT -> RgnNative.rgnSmoothGradientDescent();
            case HOST -> RgnNative.rgnSmoothHost();
            case NATURAL_CUBIC -> RgnNative.rgnSmoothNaturalCubic();
        };
    }

    public static MemorySegment write(SegmentAllocator call, Settings settings) {
        var wire = RgnSmoothingSettings.allocate(call);
        var count = settings.strategies().size();
        // K IDs are serialized once in O(K) time and temporary wire bytes.
        // Native key copies have their own preflight against the same cap.
        if (count != 0) {
            var ids = call.allocate(JAVA_INT, count);
            for (int i = 0; i < count; i++) {
                ids.setAtIndex(JAVA_INT, i, strategy(settings.strategies().get(i)));
            }
            RgnSmoothingSettings.strategies(wire, ids);
        }
        RgnSmoothingSettings.strategyCount(wire, count);
        writeParameters(wire, settings.parameters());
        return wire;
    }

    public static MemorySegment write(SegmentAllocator call, Parameters settings) {
        var wire = RgnSmoothingSettings.allocate(call);
        writeParameters(wire, settings);
        return wire;
    }

    private static void writeParameters(MemorySegment wire, Parameters settings) {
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
    }

    public static MemorySegment write(Arena call, Input input) {
        var wire = RgnSmoothingInput.allocate(call);
        GeometryWire.write(RgnSmoothingInput.sequence(wire), input.sequence());
        GeometryWire.write(RgnSmoothingInput.permissions(wire), input.permissions());
        GeometryWire.write(RgnSmoothingInput.output(wire), input.output());
        RgnSmoothingInput.modelPhases(wire, indices(call, input.modelPhases()));
        RgnSmoothingInput.fixedJunctions(wire, indices(call, input.fixedJunctions()));
        RgnSmoothingInput.modelCount(wire, input.modelPhases().size());
        RgnSmoothingInput.junctionCount(wire, input.fixedJunctions().size());
        RgnSmoothingInput.allowReshape(wire, input.allowReshape() ? 1 : 0);
        RgnSmoothingInput.work(wire, input.work());
        RgnSmoothingInput.maximumInputBytes(wire, input.maximumInputBytes());
        return wire;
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

    public static Report read(Status status, MemorySegment wire) {
        return new Report(
            status, RgnSmoothingReport.committed(wire) != 0, RgnSmoothingReport.changed(wire) != 0,
            RgnSmoothingReport.work(wire), RgnSmoothingReport.attempts(wire),
            RgnSmoothingReport.completedPasses(wire), RgnSmoothingReport.peakScratchBytes(wire),
            RgnSmoothingReport.outputBytes(wire));
    }
    /** One native configuration value codec shared by profile reports and callback snapshots. */
    public static PlanSmoothing.Configuration configuration(MemorySegment input,
                                                            List<String> keys) {
        var gradient = RgnNavigationSmoothingInfo.hasGradient(input) != 0
                           ? Optional.of(new PlanSmoothing.Gradient(
                                 RgnNavigationSmoothingInfo.gradientFidelity(input),
                                 RgnNavigationSmoothingInfo.gradientStep(input),
                                 RgnNavigationSmoothingInfo.maximumDisplacement(input),
                                 RgnNavigationSmoothingInfo.convergenceDistance(input),
                                 RgnNavigationSmoothingInfo.maximumGradientIterations(input)))
                           : Optional.<PlanSmoothing.Gradient>empty();
        var natural = RgnNavigationSmoothingInfo.hasNatural(input) != 0
                          ? Optional.of(new PlanSmoothing.Natural(
                                RgnNavigationSmoothingInfo.naturalMaximumDisplacement(input),
                                RgnNavigationSmoothingInfo.maximumAccelerationError(input)))
                          : Optional.<PlanSmoothing.Natural>empty();
        return new PlanSmoothing.Configuration(
            keys, RgnNavigationSmoothingInfo.maximumPasses(input),
            RgnNavigationSmoothingInfo.maximumAttempts(input),
            RgnNavigationSmoothingInfo.maximumSpan(input),
            RgnNavigationSmoothingInfo.maximumModels(input),
            RgnNavigationSmoothingInfo.maximumFixedJunctions(input),
            RgnNavigationSmoothingInfo.scratchBytes(input),
            RgnNavigationSmoothingInfo.outputBytes(input), gradient, natural);
    }
    public static MemorySegment callback(Arena call, CallbackStatus callbacks,
                                         SmoothingPass.Strategy strategy) {
        return RgnSmoothingCallback.allocate((user, token, available, work) -> {
            try (var borrow = Arena.ofConfined()) {
                var result = strategy.run(new SmoothingPassHandle(token, borrow), available);
                return CallbackStatus.outcome(result.status(), result.work(), available, work);
            } catch (Throwable error) {
                return callbacks.failed(error);
            }
        }, call);
    }
}
