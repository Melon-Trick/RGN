package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.NavigationShape;
import fr.vriege.beyondthestar.geometry.NavigationTransform;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;

/** Autonomous temporary occupancy. Serialize update/read/close operations.
 * Overlapping owners are reference-counted by the native Volume. A refused update preserves
 * the previous cells. Call clear() for confirmed immediate removal; close() uses native deferred
 * cleanup if allocation fails. The Volume is retained independently of its Java owner. */
@SuppressWarnings("exports")
public final class NavigationOcclusion extends NativeResource {
    /** Infrastructure owner.
     * @param runtime library
     * @param handle owned occupancy
     * @hidden */
    public NavigationOcclusion(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }
    /** Occupancy identity and size.
     * @param volumeId retained volume identity
     * @param voxelCount distinct occupied cells */
    public record Info(long volumeId, long voxelCount) {}
    /** Reads ownership metadata.
     * @return metadata */
    public Info info() {
        try (var arena = Arena.ofConfined()) {
            var out = NativeStructures.structure(arena, NativeAbi.OcclusionInfo.SIZE);
            nativeFunctions().modifiers().occlusionInfo(handle(), out);
            return new Info(
                    out.get(JAVA_LONG, NativeAbi.OcclusionInfo.VOLUME_ID),
                    out.get(JAVA_LONG, NativeAbi.OcclusionInfo.VOXEL_COUNT));
        }
    }
    /** Replaces this owner's occupied cells; duplicates are collapsed natively.
     * @param voxels coordinates */
    public void update(List<VoxelCoordinate> voxels) {
        var copy = List.copyOf(voxels);
        try (var arena = Arena.ofConfined()) {
            nativeFunctions()
                    .modifiers()
                    .occlusionUpdate(handle(), NativeGeometry.writeVoxelCoordinates(arena, copy), copy.size());
        }
    }
    /** Rasterizes a native primitive with explicit work admission.
     * @param shape sphere, capsule or oriented box
     * @param transform rigid placement
     * @param maximumVoxelTests positive tested-cell limit; refusal preserves old ownership */
    public void updateShape(NavigationShape shape, NavigationTransform transform, long maximumVoxelTests) {
        if (maximumVoxelTests <= 0) throw new IllegalArgumentException("positive raster budget required");
        try (var arena = Arena.ofConfined()) {
            nativeFunctions()
                    .modifiers()
                    .occlusionUpdateShape(
                            handle(),
                            NativeGeometry.writeNavigationShape(arena, shape),
                            NativeGeometry.writeTransform(arena, transform),
                            maximumVoxelTests);
        }
    }
    /** Removes owned occupancy, or throws while retaining it for retry. */
    public void clear() {
        nativeFunctions().modifiers().occlusionClear(handle());
    }
    /** Copies the current cell set; iteration order is unspecified.
     * @return cells */
    public List<VoxelCoordinate> voxels() {
        try (var arena = Arena.ofConfined()) {
            var count = arena.allocate(JAVA_LONG);
            nativeFunctions().modifiers().occlusionCopyVoxels(handle(), MemorySegment.NULL, 0, count);
            long size = count.get(JAVA_LONG, 0);
            var out = arena.allocate(Math.max(1, Math.multiplyExact(size, NativeAbi.Size.INT3)), 4);
            nativeFunctions().modifiers().occlusionCopyVoxels(handle(), out, size, count);
            return NativeGeometry.readVoxelCoordinates(out, count.get(JAVA_LONG, 0));
        }
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().modifiers().occlusionDestroy(value);
    }
}
