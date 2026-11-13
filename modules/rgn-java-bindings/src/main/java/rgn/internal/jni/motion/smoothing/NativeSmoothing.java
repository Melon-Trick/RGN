// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.smoothing;

import java.util.Optional;
import rgn.internal.jni.navigation.NavigationValues.Problem;
import rgn.internal.jni.navigation.plan.NativePlan.SequenceStatistics;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.support.Revision;
import rgn.support.Status;

/** Complete copied native smoothing facts. No capability or execution authority. */
public final class NativeSmoothing {
    private NativeSmoothing() {}
    public record Statistics(long work, long attempts, long shortcuts, long peakScratchBytes,
                             boolean attemptLimited, long completedPasses, long reshapes,
                             long rejectedReshapes, SequenceStatistics sequence) {}
    public record Report(Status status, MovementStatus detail, MovementRefusal refusal,
                         boolean committed, Problem problem, Revision input, Revision output,
                         Revision permissions, Optional<Revision> configuration, double inputCost,
                         double outputCost, boolean changed, long work, long conversionPeakBytes,
                         Statistics statistics, Optional<Throwable> failure) {}
}
