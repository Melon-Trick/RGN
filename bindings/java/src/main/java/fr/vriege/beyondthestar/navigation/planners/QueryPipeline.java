package fr.vriege.beyondthestar.navigation.planners;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.world.NavigationVolume;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;

/** Native compiled planner and retained policies. Each call queries the supplied current world.
 * Closing registries, planner or observer handles does not invalidate an existing pipeline.
 * Host callbacks must be thread-safe if executing this pipeline concurrently.
 */
@SuppressWarnings("exports")
public final class QueryPipeline extends NativeResource {
    QueryPipeline(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }
    /** Executes the compiled configuration with fresh endpoints.
     * @param volume current source world, in this SDK
     * @param start departure
     * @param goal destination
     * @return owned result
     */
    public NavigationPath findPath(NavigationVolume volume, Vec3 start, Vec3 goal) {
        var world = handleOf(Objects.requireNonNull(volume));
        Objects.requireNonNull(start);
        Objects.requireNonNull(goal);
        return withBorrowedHandle(owner -> {
            try (var arena = Arena.ofConfined()) {
                var from = arena.allocate(NativeAbi.Size.VEC3, 4);
                var to = arena.allocate(NativeAbi.Size.VEC3, 4);
                NativeGeometry.writeVec3(from, 0, start);
                NativeGeometry.writeVec3(to, 0, goal);
                return NativeHandles.adopt(
                        nativeFunctions().planner().pipelineFindPath(owner, world, from, to, arena),
                        value -> new NavigationPath(nativeFunctions(), value),
                        nativeFunctions().path()::pathDestroy);
            }
        });
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().planner().pipelineDestroy(value);
    }
}
