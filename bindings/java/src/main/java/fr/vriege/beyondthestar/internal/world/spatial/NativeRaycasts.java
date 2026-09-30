package fr.vriege.beyondthestar.internal.world.spatial;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.world.ConeCastQuery;
import fr.vriege.beyondthestar.navigation.world.RaycastQuery;
import fr.vriege.beyondthestar.navigation.world.VolumeVoxel;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.function.Consumer;

/** Shared ray/cone transport; all geometry decisions remain native. */
public final class NativeRaycasts {
    private NativeRaycasts() {}

    public static MemorySegment query(Arena arena, RaycastQuery query) {
        var output = NativeStructures.structure(arena, NativeAbi.RaycastQuery.SIZE);
        NativeGeometry.writeVec3(output, NativeAbi.RaycastQuery.START, query.start());
        NativeGeometry.writeVec3(output, NativeAbi.RaycastQuery.END, query.end());
        output.set(JAVA_FLOAT, NativeAbi.RaycastQuery.RADIUS, query.radius());
        output.set(JAVA_INT, NativeAbi.RaycastQuery.COLLECT_TRAVERSAL, query.collectTraversal() ? 1 : 0);
        return output;
    }

    public static MemorySegment query(Arena arena, ConeCastQuery query) {
        var output = NativeStructures.structure(arena, NativeAbi.ConeCastQuery.SIZE);
        NativeGeometry.writeVec3(output, NativeAbi.ConeCastQuery.ORIGIN, query.origin());
        NativeGeometry.writeVec3(output, NativeAbi.ConeCastQuery.DIRECTION, query.direction());
        output.set(JAVA_FLOAT, NativeAbi.ConeCastQuery.LENGTH, query.length());
        output.set(JAVA_FLOAT, NativeAbi.ConeCastQuery.HALF_ANGLE_RADIANS, query.halfAngleRadians());
        output.set(JAVA_LONG, NativeAbi.ConeCastQuery.MAXIMUM_RESULTS, query.maximumResults());
        return output;
    }

    public static List<VolumeVoxel> voxels(long count, Consumer<MemorySegment> copy) {
        int size = Math.toIntExact(count);
        try (var arena = Arena.ofConfined()) {
            var data = arena.allocate(Math.multiplyExact(count, NativeAbi.VolumeVoxel.SIZE), JAVA_LONG.byteAlignment());
            copy.accept(data);
            var result = new ArrayList<VolumeVoxel>(size);
            for (int i = 0; i < size; i++) {
                var item = data.asSlice((long) i * NativeAbi.VolumeVoxel.SIZE, NativeAbi.VolumeVoxel.SIZE);
                result.add(new VolumeVoxel(
                        item.get(JAVA_LONG, NativeAbi.VolumeVoxel.VOLUME),
                        NativeGeometry.readVoxelCoordinate(item, NativeAbi.VolumeVoxel.VOXEL)));
            }
            return List.copyOf(result);
        }
    }
}
