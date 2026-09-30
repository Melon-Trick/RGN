package fr.vriege.beyondthestar.internal.calls.volume;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.longCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofLong;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;
import java.util.List;

/** Typed volume ABI adapter; execution remains native. */
public final class NativeVolumeCalls {
    private final NativeCallContext context;
    private final MethodHandle volumeRepair;
    private final MethodHandle volumeCaptureProvider;
    private final MethodHandle volumeCreate;
    private final MethodHandle volumeDestroy;
    private final MethodHandle volumeId;
    private final MethodHandle volumeSetOccupied;
    private final MethodHandle volumeReplaceOccupied;

    public NativeVolumeCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        volumeRepair =
                bind(linker, dispatch, NativeAbi.Api.VOLUME_REPAIR, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        volumeCaptureProvider = bind(linker, dispatch, NativeAbi.Api.VOLUME_CAPTURE_PROVIDER, ofInt(ADDRESS, ADDRESS));
        volumeCreate = bind(linker, dispatch, NativeAbi.Api.VOLUME_CREATE, ofInt(ADDRESS, ADDRESS));
        volumeDestroy = bind(linker, dispatch, NativeAbi.Api.VOLUME_DESTROY, ofVoid(ADDRESS));
        volumeId = bind(linker, dispatch, NativeAbi.Api.VOLUME_ID, ofLong(ADDRESS));
        volumeSetOccupied = bind(
                linker,
                dispatch,
                NativeAbi.Api.VOLUME_SET_OCCUPIED,
                ofInt(ADDRESS, JAVA_INT, JAVA_INT, JAVA_INT, JAVA_INT));
        volumeReplaceOccupied = bind(
                linker,
                dispatch,
                NativeAbi.Api.VOLUME_REPLACE_OCCUPIED,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
    }

    public MemorySegment volumeRepair(
            MemorySegment volume, MemorySegment path, MemorySegment query, MemorySegment settings, Arena arena) {
        return this.context.outputHandle(volumeRepair, "volume_repair", arena, volume, path, query, settings);
    }

    public MemorySegment volumeCaptureProvider(MemorySegment volume, Arena arena) {
        return this.context.outputHandle(volumeCaptureProvider, "volume_capture_provider", arena, volume);
    }

    public MemorySegment volumeCreate(MemorySegment config, Arena arena) {
        MemorySegment output = arena.allocate(ADDRESS);
        this.context.check(intCall(volumeCreate, config, output));
        return NativeCallContext.requireHandle(output.get(ADDRESS, 0), "volume");
    }

    public void volumeDestroy(MemorySegment handle) {
        voidCall(volumeDestroy, handle);
    }

    public long volumeId(MemorySegment handle) {
        return longCall(volumeId, handle);
    }

    public void volumeSetOccupied(MemorySegment handle, int x, int y, int z, boolean occupied) {
        this.context.check(intCall(volumeSetOccupied, handle, x, y, z, occupied ? 1 : 0));
    }

    public long volumeReplaceOccupied(MemorySegment handle, Bounds3 area, List<VoxelCoordinate> occupiedCoordinates) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment nativeArea = arena.allocate(NativeAbi.Size.AABB, 4);
            NativeGeometry.writeBounds(nativeArea, 0, area);
            MemorySegment coordinates = NativeGeometry.writeVoxelCoordinates(arena, occupiedCoordinates);
            MemorySegment changed = arena.allocate(JAVA_LONG);
            this.context.check(intCall(
                    volumeReplaceOccupied,
                    handle,
                    nativeArea,
                    coordinates,
                    (long) occupiedCoordinates.size(),
                    changed));
            return changed.get(JAVA_LONG, 0);
        }
    }
}
