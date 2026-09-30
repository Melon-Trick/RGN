package fr.vriege.beyondthestar.internal.surface;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.navigation.engine.SurfaceNavigationConfig;
import java.lang.foreign.MemorySegment;

/** Internal ABI codec owned by surface. */
public final class NativeSurfaceCodec {
    static {
        NativeStructures.requireSupportedRuntime();
    }

    private NativeSurfaceCodec() {}

    public static void writeSurfaceConfig(MemorySegment target, SurfaceNavigationConfig config) {
        target.set(
                JAVA_FLOAT, NativeAbi.SurfaceSettings.MAXIMUM_PROJECTION_DISTANCE, config.maximumProjectionDistance());
        target.set(JAVA_FLOAT, NativeAbi.SurfaceSettings.EDGE_WELD_TOLERANCE, config.edgeWeldTolerance());
        target.set(
                JAVA_FLOAT, NativeAbi.SurfaceSettings.MAXIMUM_NORMAL_ANGLE_DEGREES, config.maximumNormalAngleDegrees());
        target.set(JAVA_FLOAT, NativeAbi.SurfaceSettings.NORMAL_CHANGE_COST, config.normalChangeCost());
        target.set(JAVA_LONG, NativeAbi.SurfaceSettings.MAXIMUM_TRIANGLES, config.maximumTriangles());
        target.set(JAVA_LONG, NativeAbi.SurfaceSettings.MAXIMUM_EDGES, config.maximumEdges());
    }
}
