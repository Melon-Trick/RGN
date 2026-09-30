package fr.vriege.beyondthestar.internal;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.navigation.world.VolumeQueryView;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.Linker;
import java.lang.foreign.MemoryLayout;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import java.lang.foreign.StructLayout;
import java.lang.invoke.MethodHandle;
import java.util.Optional;

/** Scoped bridge for the shared plugin volume view. */
public final class NativeVolumeView implements VolumeQueryView {
    static VoxelCoordinate coordinate(MemorySegment value) {
        return new VoxelCoordinate(value.get(JAVA_INT, 0), value.get(JAVA_INT, 4), value.get(JAVA_INT, 8));
    }

    static final StructLayout INT3 = MemoryLayout.structLayout(JAVA_INT, JAVA_INT, JAVA_INT);
    private static final StructLayout VEC3 = MemoryLayout.structLayout(JAVA_FLOAT, JAVA_FLOAT, JAVA_FLOAT);
    private final MemorySegment view, context;
    private final Runnable guard;
    private final MethodHandle contains, occupied, clearance, center;

    @SuppressWarnings("restricted")
    private NativeVolumeView(MemorySegment pointer, Runnable guard) {
        this.guard = guard;
        view = pointer.reinterpret(NativeAbi.PluginVolumeView.SIZE);
        context = view.get(ADDRESS, NativeAbi.PluginVolumeView.CONTEXT);
        var linker = Linker.nativeLinker();
        contains = linker.downcallHandle(
                view.get(ADDRESS, NativeAbi.PluginVolumeView.CONTAINS), FunctionDescriptor.of(JAVA_INT, ADDRESS, INT3));
        occupied = linker.downcallHandle(
                view.get(ADDRESS, NativeAbi.PluginVolumeView.OCCUPIED), FunctionDescriptor.of(JAVA_INT, ADDRESS, INT3));
        clearance = linker.downcallHandle(
                view.get(ADDRESS, NativeAbi.PluginVolumeView.CLEARANCE),
                FunctionDescriptor.of(JAVA_FLOAT, ADDRESS, INT3, JAVA_FLOAT));
        center = linker.downcallHandle(
                view.get(ADDRESS, NativeAbi.PluginVolumeView.VOXEL_CENTER), FunctionDescriptor.of(VEC3, ADDRESS, INT3));
    }

    public static Optional<VolumeQueryView> optional(MemorySegment pointer, Runnable guard) {
        return NativeHandles.optionalView(pointer, guard, NativeVolumeView::new);
    }

    @Override
    public Bounds3 bounds() {
        guard.run();
        return NativeGeometry.readBounds(view, NativeAbi.PluginVolumeView.BOUNDS);
    }

    @Override
    public VoxelCoordinate dimensions() {
        guard.run();
        long offset = NativeAbi.PluginVolumeView.DIMENSIONS;
        return coordinate(view.asSlice(offset, INT3.byteSize()));
    }

    @Override
    public float voxelSize() {
        guard.run();
        return view.get(JAVA_FLOAT, NativeAbi.PluginVolumeView.VOXEL_SIZE);
    }

    @Override
    public long revision() {
        guard.run();
        return view.get(JAVA_LONG, NativeAbi.PluginVolumeView.REVISION);
    }

    static MemorySegment coordinate(Arena arena, VoxelCoordinate value) {
        var result = arena.allocate(INT3);
        result.set(JAVA_INT, 0, value.x());
        result.set(JAVA_INT, 4, value.y());
        result.set(JAVA_INT, 8, value.z());
        return result;
    }

    private boolean test(MethodHandle function, VoxelCoordinate value) {
        guard.run();
        try (Arena arena = Arena.ofConfined()) {
            return (int) function.invokeExact(context, coordinate(arena, value)) != 0;
        } catch (Throwable failure) {
            throw new IllegalStateException("volume query failed", failure);
        }
    }

    @Override
    public boolean contains(VoxelCoordinate value) {
        return test(contains, value);
    }

    @Override
    public boolean occupied(VoxelCoordinate value) {
        return test(occupied, value);
    }

    @Override
    public float clearance(VoxelCoordinate value, float maximumDistance) {
        guard.run();
        if (!Float.isFinite(maximumDistance) || maximumDistance < 0)
            throw new IllegalArgumentException("invalid clearance distance");
        try (Arena arena = Arena.ofConfined()) {
            return (float) clearance.invokeExact(context, coordinate(arena, value), maximumDistance);
        } catch (Throwable failure) {
            throw new IllegalStateException("volume clearance failed", failure);
        }
    }

    @Override
    public Vec3 voxelCenter(VoxelCoordinate value) {
        guard.run();
        try (Arena arena = Arena.ofConfined()) {
            var result =
                    (MemorySegment) center.invokeExact((SegmentAllocator) arena, context, coordinate(arena, value));
            return NativeGeometry.readVec3(result, 0);
        } catch (Throwable failure) {
            throw new IllegalStateException("volume center failed", failure);
        }
    }
}
