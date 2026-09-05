package fr.vriege.beyondthestar.navigation.trajectory;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.navigation.engine.NavigationLinkConstraint;
import fr.vriege.beyondthestar.navigation.engine.NavigationTransitionMotion;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Optional;

/** Shared ABI decoding and sampling preconditions for fitted trajectories and captured plans. */
final class TrajectoryCodec {
    private TrajectoryCodec() {}

    static void requireDistance(float distance) {
        if (!Float.isFinite(distance) || distance < 0.0F) {
            throw new IllegalArgumentException("distance must be finite and nonnegative");
        }
    }

    static TrajectoryInfo readInfo(MemorySegment info) {
        return new TrajectoryInfo(
                info.get(JAVA_FLOAT, NativeAbi.TrajectoryInfo.LENGTH),
                info.get(JAVA_LONG, NativeAbi.TrajectoryInfo.SEGMENT_COUNT),
                info.get(JAVA_LONG, NativeAbi.TrajectoryInfo.SAMPLE_COUNT),
                info.get(JAVA_LONG, NativeAbi.TrajectoryInfo.VOLUME_REVISION));
    }

    static MotionPlanSegmentInfo readSegmentInfo(MemorySegment info) {
        return new MotionPlanSegmentInfo(
                info.get(JAVA_LONG, NativeAbi.MotionPlanSegmentInfo.PROVIDER),
                info.get(JAVA_LONG, NativeAbi.MotionPlanSegmentInfo.DOMAIN),
                info.get(JAVA_LONG, NativeAbi.MotionPlanSegmentInfo.FIRST_PATH_POINT),
                info.get(JAVA_LONG, NativeAbi.MotionPlanSegmentInfo.LAST_PATH_POINT),
                info.get(JAVA_INT, NativeAbi.MotionPlanSegmentInfo.HAS_DEPARTURE) != 0);
    }

    static MotionPlanAction readAction(MemorySegment info, List<Vec3> guide) {
        NavigationTransitionMotion motion =
                switch (info.get(JAVA_INT, NativeAbi.MotionPlanActionInfo.MOTION)) {
                    case 0 -> NavigationTransitionMotion.UNCONSTRAINED;
                    case 1 -> NavigationTransitionMotion.BALLISTIC;
                    case 2 -> NavigationTransitionMotion.GUIDED;
                    default -> throw new IllegalStateException("unsupported native transition motion");
                };
        NavigationLinkConstraint constraint = new NavigationLinkConstraint(
                motion,
                NativeMemory.readVec3(info, NativeAbi.MotionPlanActionInfo.ENTRY_DIRECTION),
                NativeMemory.readVec3(info, NativeAbi.MotionPlanActionInfo.EXIT_DIRECTION),
                info.get(JAVA_FLOAT, NativeAbi.MotionPlanActionInfo.DIRECTION_TOLERANCE),
                info.get(JAVA_FLOAT, NativeAbi.MotionPlanActionInfo.MINIMUM_SPEED),
                info.get(JAVA_FLOAT, NativeAbi.MotionPlanActionInfo.MAXIMUM_SPEED),
                info.get(JAVA_FLOAT, NativeAbi.MotionPlanActionInfo.DURATION),
                NativeMemory.readVec3(info, NativeAbi.MotionPlanActionInfo.GRAVITY),
                guide);
        return new MotionPlanAction(
                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.TRANSITION),
                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.FROM_PROVIDER),
                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.TO_PROVIDER),
                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.ACTION),
                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.USER_DATA),
                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.PATH_POINT_INDEX),
                info.get(JAVA_FLOAT, NativeAbi.MotionPlanActionInfo.TRAVERSAL_COST),
                NativeMemory.readVec3(info, NativeAbi.MotionPlanActionInfo.TAKEOFF),
                NativeMemory.readVec3(info, NativeAbi.MotionPlanActionInfo.LANDING),
                constraint,
                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.PROVIDER_SOURCE) == 0
                        ? Optional.empty()
                        : Optional.of(new MotionPlanProviderLink(
                                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.PROVIDER_DOMAIN),
                                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.PROVIDER_SOURCE),
                                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.PROVIDER_REFERENCE))));
    }

    static MotionPlanDiagnostics readDiagnostics(MemorySegment info) {
        Optional<TrajectoryConstraintStamp> stamp =
                info.get(JAVA_INT, NativeAbi.MotionPlanDiagnostics.HAS_CONSTRAINT_STAMP) == 0
                        ? Optional.empty()
                        : Optional.of(new TrajectoryConstraintStamp(
                                info.get(JAVA_LONG, NativeAbi.MotionPlanDiagnostics.CONSTRAINT_DOMAIN),
                                info.get(JAVA_LONG, NativeAbi.MotionPlanDiagnostics.CONSTRAINT_SOURCE),
                                info.get(JAVA_LONG, NativeAbi.MotionPlanDiagnostics.CONSTRAINT_REVISION)));
        return new MotionPlanDiagnostics(
                TrajectoryFittingStatus.fromNative(info.get(JAVA_INT, NativeAbi.MotionPlanDiagnostics.FITTING_STATUS)),
                stamp);
    }

    static TrajectorySample readSample(MemorySegment sample) {
        return new TrajectorySample(
                NativeMemory.readVec3(sample, NativeAbi.TrajectorySample.POSITION),
                NativeMemory.readVec3(sample, NativeAbi.TrajectorySample.TANGENT),
                NativeMemory.readVec3(sample, NativeAbi.TrajectorySample.FACING),
                sample.get(JAVA_FLOAT, NativeAbi.TrajectorySample.DISTANCE),
                sample.get(JAVA_FLOAT, NativeAbi.TrajectorySample.NORMALIZED_DISTANCE),
                sample.get(JAVA_FLOAT, NativeAbi.TrajectorySample.CURVATURE),
                sample.get(JAVA_LONG, NativeAbi.TrajectorySample.SEGMENT));
    }
}
