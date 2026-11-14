// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.navigation;

import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import rgn.motion.smoothing.PlanSmoothing;

/** Owned setup values shared by binding backends, distinct from copied native diagnostics. */
public record
    SmoothingSelection(PlanSmoothing.Parameters parameters, List<AlgorithmKey> strategies) {
    public SmoothingSelection {
        Objects.requireNonNull(parameters);
        Objects.requireNonNull(strategies);
        int count = strategies.size();
        if (count < 0 || count > parameters.limits().maximumPasses())
            throw new IllegalArgumentException("Smoothing selection exceeds its pass cap");
        strategies = capture(strategies, count);
    }
    private static <T> List<T> capture(List<T> source, int count) {
        // P references: O(P) time and retained slots, admitted by the explicit
        // pass cap before allocation. No untrusted toArray; source stays stable.
        // Native descriptors/characters, JVM and allocator metadata are separate.
        var copied = new ArrayList<T>(count);
        for (int index = 0; index < count; ++index)
            copied.add(Objects.requireNonNull(source.get(index)));
        if (source.size() != count)
            throw new IllegalStateException("Smoothing inputs changed during capture");
        return List.copyOf(copied);
    }
    public static SmoothingSelection builtin(PlanSmoothing.Settings settings) {
        Objects.requireNonNull(settings);
        var keys = new ArrayList<AlgorithmKey>(settings.strategies().size());
        for (var value : settings.strategies())
            keys.add(AlgorithmKey.of(value));
        return new SmoothingSelection(settings.parameters(), keys);
    }
}
