package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.world.spatial.NativeRaycasts;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;

/** Owned immutable native hit and traversal buffers, independent of source handles. */
@SuppressWarnings("exports")
public final class RaycastResult extends NativeResource {
    /** Infrastructure owner.
     * @param runtime library
     * @param handle owned result
     * @hidden */
    public RaycastResult(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }
    /** Native ray diagnostic.
     * @param blocked collision flag
     * @param fraction segment fraction
     * @param position native result position
     * @param normal hit normal
     * @param voxel hit cell
     * @param visitedVoxelCount total native visits
     * @param volume hit Volume identity, zero for no hit
     * @param traversalCount count across sources
     * @param hitTraversalCount count in the selected native ray */
    public record Info(
            boolean blocked,
            float fraction,
            Vec3 position,
            Vec3 normal,
            VoxelCoordinate voxel,
            long visitedVoxelCount,
            long volume,
            long traversalCount,
            long hitTraversalCount) {}
    /** Reads native metadata.
     * @return immutable metadata */
    public Info info() {
        try (var arena = Arena.ofConfined()) {
            var data = NativeStructures.structure(arena, NativeAbi.RaycastInfo.SIZE);
            nativeFunctions().spatial().raycastInfo(handle(), data);
            return new Info(
                    data.get(JAVA_INT, NativeAbi.RaycastInfo.BLOCKED) != 0,
                    data.get(JAVA_FLOAT, NativeAbi.RaycastInfo.FRACTION),
                    NativeGeometry.readVec3(data, NativeAbi.RaycastInfo.POSITION),
                    NativeGeometry.readVec3(data, NativeAbi.RaycastInfo.NORMAL),
                    NativeGeometry.readVoxelCoordinate(data, NativeAbi.RaycastInfo.VOXEL),
                    data.get(JAVA_LONG, NativeAbi.RaycastInfo.VISITED_VOXEL_COUNT),
                    data.get(JAVA_LONG, NativeAbi.RaycastInfo.VOLUME),
                    data.get(JAVA_LONG, NativeAbi.RaycastInfo.TRAVERSAL_COUNT),
                    data.get(JAVA_LONG, NativeAbi.RaycastInfo.HIT_TRAVERSAL_COUNT));
        }
    }
    /** Copies visits in source order, preserving volume identities and repeated visits.
     * @return immutable cells; empty when collection was disabled */
    public List<VolumeVoxel> traversal() {
        return traversal(false);
    }
    /** Copies the selected hit's local native traversal; a scalar clear ray retains its visits.
     * @return immutable cells */
    public List<VolumeVoxel> hitTraversal() {
        return traversal(true);
    }

    private List<VolumeVoxel> traversal(boolean hitOnly) {
        var info = info();
        long count = hitOnly ? info.hitTraversalCount() : info.traversalCount();
        return NativeRaycasts.voxels(
                count, out -> nativeFunctions().spatial().raycastTraversal(handle(), hitOnly ? 1 : 0, 0, count, out));
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().spatial().raycastDestroy(value);
    }
}
