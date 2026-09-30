package fr.vriege.beyondthestar.internal.world;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import java.lang.foreign.MemorySegment;

/** Internal ABI codec owned by world. */
public final class NativeVolumeCodec {
    static {
        NativeStructures.requireSupportedRuntime();
    }

    private NativeVolumeCodec() {}

    public static VolumeConfig readVolumeConfig(MemorySegment data, long offset) {
        var value = data.asSlice(offset, NativeAbi.Size.VOLUME_CONFIG);
        return new VolumeConfig(
                NativeGeometry.readBounds(value, NativeAbi.VolumeConfig.BOUNDS),
                value.get(JAVA_FLOAT, NativeAbi.VolumeConfig.VOXEL_SIZE),
                value.get(JAVA_LONG, NativeAbi.VolumeConfig.MAXIMUM_VOXELS),
                value.get(JAVA_LONG, NativeAbi.VolumeConfig.MAXIMUM_DISTANCE_FIELD_VOXELS),
                value.get(JAVA_FLOAT, NativeAbi.VolumeConfig.MAXIMUM_PROPAGATED_DISTANCE),
                value.get(JAVA_FLOAT, NativeAbi.VolumeConfig.OBSTACLE_PADDING));
    }

    public static void writeVolumeConfig(MemorySegment target, VolumeConfig config) {
        NativeGeometry.writeBounds(target, NativeAbi.VolumeConfig.BOUNDS, config.bounds());
        target.set(JAVA_FLOAT, NativeAbi.VolumeConfig.VOXEL_SIZE, config.voxelSize());
        target.set(JAVA_LONG, NativeAbi.VolumeConfig.MAXIMUM_VOXELS, config.maximumVoxels());
        target.set(
                JAVA_LONG, NativeAbi.VolumeConfig.MAXIMUM_DISTANCE_FIELD_VOXELS, config.maximumDistanceFieldVoxels());
        target.set(JAVA_FLOAT, NativeAbi.VolumeConfig.MAXIMUM_PROPAGATED_DISTANCE, config.maximumPropagatedDistance());
        target.set(JAVA_FLOAT, NativeAbi.VolumeConfig.OBSTACLE_PADDING, config.obstaclePadding());
    }
}
