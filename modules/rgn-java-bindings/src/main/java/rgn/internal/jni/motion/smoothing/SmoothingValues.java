// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.smoothing;

import java.util.Objects;
import java.util.function.Function;
import rgn.internal.jni.movement.MovementValues;
import rgn.internal.jni.navigation.NavigationValues;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.SmoothingPass;

/** Public result policy over actual compiler facts, without retained state or another compiler. */
public final class SmoothingValues {
    private SmoothingValues() {}

    public static PlanSmoothing.Report
    standalone(SmoothingPass.Strategy host,
               Function<SmoothingPass.Strategy, NativeSmoothing.Report> run) {
        // Keep the Java cause while C++ checks the live world, then return
        // through the public exception policy. The existing grant is unchanged.
        var strategy = new NativeSmoothingPass.StandaloneStrategy(host);
        var value = run.apply(strategy);
        strategy.rethrowFailure();
        return report(value);
    }

    public static PlanSmoothing.Report report(NativeSmoothing.Report value) {
        Objects.requireNonNull(value);
        if (value.failure().isPresent())
            throw new IllegalStateException("RGN smoothing callback failed",
                                            value.failure().orElseThrow());
        var statistics = value.statistics();
        var status = value.problem().issue() == NavigationValues.Issue.NONE
                         ? MovementValues.status(value.detail())
                         : value.status();
        // O(1) copied fields, no owner, callback or grant. Native sequence payload
        // is its actual resident bytes; it is not the Java/wire/conversion footprint.
        return new PlanSmoothing.Report(status, value.committed(), value.changed(), value.work(),
                                        statistics.attempts(), statistics.completedPasses(),
                                        statistics.peakScratchBytes(),
                                        statistics.sequence().retainedBytes());
    }
}
