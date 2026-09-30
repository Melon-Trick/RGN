package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.world.spatial.NativeRaycasts;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;

/** Owned immutable native cone occupancy result. */
@SuppressWarnings("exports")
public final class ConeCastResult extends NativeResource {
    /** Infrastructure owner.
     * @param runtime library
     * @param handle result
     * @hidden */
    public ConeCastResult(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }
    /** Native work and output diagnostic.
     * @param testedVoxelCount tested occupied cells
     * @param voxelCount emitted cells
     * @param truncated native output limit flag */
    public record Info(long testedVoxelCount, long voxelCount, boolean truncated) {}
    /** Reads native counters.
     * @return metadata */
    public Info info() {
        try (var arena = Arena.ofConfined()) {
            var data = NativeStructures.structure(arena, NativeAbi.ConeCastInfo.SIZE);
            nativeFunctions().spatial().coneInfo(handle(), data);
            return new Info(
                    data.get(JAVA_LONG, NativeAbi.ConeCastInfo.TESTED_VOXEL_COUNT),
                    data.get(JAVA_LONG, NativeAbi.ConeCastInfo.VOXEL_COUNT),
                    data.get(JAVA_INT, NativeAbi.ConeCastInfo.TRUNCATED) != 0);
        }
    }
    /** Copies Volume-qualified cells in native enumeration order.
     * @return immutable cells */
    public List<VolumeVoxel> voxels() {
        long count = info().voxelCount();
        return NativeRaycasts.voxels(count, out -> nativeFunctions().spatial().coneVoxels(handle(), 0, count, out));
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().spatial().coneDestroy(value);
    }
}
