package fr.vriege.beyondthestar.navigation.trajectory;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import java.lang.foreign.MemorySegment;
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
                NativeGeometry.readVec3(sample, NativeAbi.TrajectorySample.POSITION),
                NativeGeometry.readVec3(sample, NativeAbi.TrajectorySample.TANGENT),
                NativeGeometry.readVec3(sample, NativeAbi.TrajectorySample.FACING),
                sample.get(JAVA_FLOAT, NativeAbi.TrajectorySample.DISTANCE),
                sample.get(JAVA_FLOAT, NativeAbi.TrajectorySample.NORMALIZED_DISTANCE),
                sample.get(JAVA_FLOAT, NativeAbi.TrajectorySample.CURVATURE),
                sample.get(JAVA_LONG, NativeAbi.TrajectorySample.SEGMENT));
    }
}
