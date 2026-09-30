package fr.vriege.beyondthestar.navigation.engine;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.ground.NativeGroundCodec;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingUpdate;
import fr.vriege.beyondthestar.runtime.NativeException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;

/** Borrowed-buffer transport only: generation, selection and rollback all belong to native. */
final class GroundLodTransport {
    private GroundLodTransport() {}

    static List<GroundStream> build(
            NavigationEngine engine,
            NativeFunctions functions,
            MemorySegment handle,
            TriangleMesh geometry,
            Bounds3 bounds,
            List<GroundLodLevel> requested) {
        Objects.requireNonNull(geometry, "geometry");
        Objects.requireNonNull(bounds, "bounds");
        var levels = List.copyOf(requested);
        if (levels.isEmpty()) throw new IllegalArgumentException("levels must be non-empty");
        try (var arena = Arena.ofConfined()) {
            var triangles = NativeGeometry.writeTriangles(arena, geometry);
            var nativeBounds = arena.allocate(NativeAbi.Size.AABB, Float.BYTES);
            NativeGeometry.writeBounds(nativeBounds, 0, bounds);
            var pointers = arena.allocate((long) levels.size() * ADDRESS.byteSize(), ADDRESS.byteAlignment());
            var info = NativeStructures.structure(arena, NativeAbi.Size.GROUND_LOD_RESULT_INFO);
            var regions = new MemorySegment[levels.size()];
            var updates = new MemorySegment[levels.size()];
            var result = new ArrayList<GroundStream>(levels.size());
            for (int index = 0; index < levels.size(); ++index) {
                var level = levels.get(index);
                var ground = NativeStructures.structure(arena, NativeAbi.Size.GROUND_SETTINGS);
                var streaming = NativeStructures.structure(arena, NativeAbi.Size.GROUND_STREAMING_SETTINGS);
                var request = NativeStructures.structure(arena, NativeAbi.Size.GROUND_LOD_LEVEL_REQUEST);
                NativeGroundCodec.writeGroundConfig(ground, level.ground());
                NativeGroundCodec.writeGroundStreamingConfig(streaming, level.streaming(), level.policy());
                regions[index] = NativeStructures.structure(arena, NativeAbi.Size.ENGINE_REGION_INFO);
                updates[index] = NativeStructures.structure(arena, NativeAbi.Size.GROUND_STREAMING_UPDATE);
                request.set(ADDRESS, NativeAbi.GroundLodLevelRequest.GROUND, ground);
                request.set(ADDRESS, NativeAbi.GroundLodLevelRequest.STREAMING, streaming);
                request.set(ADDRESS, NativeAbi.GroundLodLevelRequest.OUTPUT_REGION, regions[index]);
                request.set(ADDRESS, NativeAbi.GroundLodLevelRequest.OUTPUT_UPDATE, updates[index]);
                pointers.setAtIndex(ADDRESS, index, request);
            }
            try {
                functions
                        .engineWorld()
                        .engineBuildGroundLod(
                                handle,
                                triangles,
                                geometry.triangleCount(),
                                nativeBounds,
                                pointers,
                                levels.size(),
                                info);
            } catch (NativeException failure) {
                long count = info.get(JAVA_LONG, NativeAbi.GroundLodResultInfo.ATTEMPTED_LEVEL_COUNT);
                if (count < 0 || count > levels.size())
                    throw new IllegalStateException("invalid native LOD update count", failure);
                var attempted = new ArrayList<GroundStreamingUpdate>((int) count);
                for (int index = 0; index < count; ++index)
                    attempted.add(NativeGroundCodec.readGroundStreamingUpdate(updates[index]));
                throw new GroundLodBuildException(
                        failure,
                        GroundLodBuildStage.fromNative(info.get(JAVA_INT, NativeAbi.GroundLodResultInfo.STAGE)),
                        info.get(JAVA_LONG, NativeAbi.GroundLodResultInfo.FAILED_LEVEL),
                        info.get(JAVA_LONG, NativeAbi.GroundLodResultInfo.INPUT_TRIANGLE_COUNT),
                        attempted);
            }
            for (int index = 0; index < levels.size(); ++index) {
                var level = levels.get(index);
                result.add(new GroundStream(
                        engine,
                        engine.readRegion(regions[index]),
                        level.ground(),
                        level.streaming(),
                        NativeGroundCodec.readGroundStreamingUpdate(updates[index])));
            }
            return List.copyOf(result);
        }
    }
}
