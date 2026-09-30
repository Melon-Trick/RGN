package fr.vriege.beyondthestar.internal.ground;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.ground.GroundBuildTimings;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationInfo;
import java.lang.foreign.MemorySegment;

/** Canonical decoder for the versioned native Ground summary structure. */
public final class NativeGroundInfo {
    private NativeGroundInfo() {}

    /** Decodes one initialized and populated native Ground summary. */
    public static GroundNavigationInfo read(MemorySegment info) {
        return new GroundNavigationInfo(
                NativeGeometry.readBounds(info, NativeAbi.GroundInfo.BOUNDS),
                info.get(JAVA_INT, NativeAbi.GroundInfo.WIDTH),
                info.get(JAVA_INT, NativeAbi.GroundInfo.DEPTH),
                info.get(JAVA_LONG, NativeAbi.GroundInfo.TRIANGLE_COUNT),
                info.get(JAVA_LONG, NativeAbi.GroundInfo.WALKABLE_TRIANGLE_COUNT),
                info.get(JAVA_LONG, NativeAbi.GroundInfo.SPAN_COUNT),
                info.get(JAVA_LONG, NativeAbi.GroundInfo.POLYGON_COUNT),
                info.get(JAVA_LONG, NativeAbi.GroundInfo.GENERATED_LINK_COUNT),
                new GroundBuildTimings(
                        info.get(JAVA_LONG, NativeAbi.GroundInfo.GEOMETRY_NANOSECONDS),
                        info.get(JAVA_LONG, NativeAbi.GroundInfo.RASTERIZATION_NANOSECONDS),
                        info.get(JAVA_LONG, NativeAbi.GroundInfo.REGIONS_NANOSECONDS),
                        info.get(JAVA_LONG, NativeAbi.GroundInfo.CONTOURS_NANOSECONDS),
                        info.get(JAVA_LONG, NativeAbi.GroundInfo.POLYGON_MESH_NANOSECONDS),
                        info.get(JAVA_LONG, NativeAbi.GroundInfo.DETAIL_MESH_NANOSECONDS),
                        info.get(JAVA_LONG, NativeAbi.GroundInfo.LINKS_NANOSECONDS),
                        info.get(JAVA_LONG, NativeAbi.GroundInfo.NAVIGATION_DATA_NANOSECONDS),
                        info.get(JAVA_LONG, NativeAbi.GroundInfo.TOTAL_NANOSECONDS)));
    }
}
