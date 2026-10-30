package fr.vriege.rgn.internal.motion.execution;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.navigation.models.DrivenStepOrigin;
import fr.vriege.rgn.navigation.models.DrivenStepReceipt;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraintStamp;
import java.lang.foreign.MemorySegment;
import java.util.Optional;

/** Pure sidecar decoder shared by controller and Engine; no status/work inference. */
public final class NativeDrivenReceipt {
    private NativeDrivenReceipt() {}

    public static Optional<DrivenStepReceipt> read(MemorySegment value) {
        // Fixed-size O(1) time and auxiliary/retained memory per decoded value.
        // No callbacks, queries, borrowed pointers or state are retained. Arena,
        // model/admission and host-application costs remain with their owners.
        // This is transport, not an asymptotic or measured optimization.
        if (value.get(JAVA_INT, NativeAbi.DrivenStepReceipt.PRESENT) == 0) return Optional.empty();
        var origin =
                switch (value.get(JAVA_INT, NativeAbi.DrivenStepReceipt.ORIGIN)) {
                    case 0 -> DrivenStepOrigin.MODEL;
                    case 1 -> DrivenStepOrigin.HOST_PARKING;
                    case 2 -> DrivenStepOrigin.RESERVED_HOLD;
                    case 3 -> DrivenStepOrigin.ACTION_PREDICTION;
                    case 4 -> DrivenStepOrigin.OBSERVED_ACTION_ACKNOWLEDGEMENT;
                    default -> throw new IllegalStateException("unknown native driven producer");
                };
        Optional<TrajectoryConstraintStamp> stamp = Optional.empty();
        if (value.get(JAVA_INT, NativeAbi.DrivenStepReceipt.HAS_CONSTRAINT) != 0) {
            var source = value.asSlice(NativeAbi.DrivenStepReceipt.CONSTRAINT);
            stamp = Optional.of(new TrajectoryConstraintStamp(
                    source.get(JAVA_LONG, NativeAbi.CollisionStamp.DOMAIN),
                    source.get(JAVA_LONG, NativeAbi.CollisionStamp.SOURCE),
                    source.get(JAVA_LONG, NativeAbi.CollisionStamp.REVISION)));
        }
        return Optional.of(new DrivenStepReceipt(origin, stamp));
    }
}
