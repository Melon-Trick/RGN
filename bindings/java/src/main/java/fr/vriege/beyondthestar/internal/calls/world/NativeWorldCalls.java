package fr.vriege.beyondthestar.internal.calls.world;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed world ABI adapter; execution remains native. */
public final class NativeWorldCalls {
    private final NativeCallContext context;
    private final MethodHandle worldCreate;
    private final MethodHandle worldDestroy;
    private final MethodHandle worldAddVolume;
    private final MethodHandle worldRemoveVolume;
    private final MethodHandle worldCaptureSnapshot;
    private final MethodHandle snapshotDestroy;
    private final MethodHandle snapshotGetInfo;
    private final MethodHandle snapshotFindPath;

    public NativeWorldCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        worldCreate = bind(linker, dispatch, NativeAbi.Api.WORLD_CREATE, ofInt(ADDRESS, ADDRESS));
        worldDestroy = bind(linker, dispatch, NativeAbi.Api.WORLD_DESTROY, ofVoid(ADDRESS));
        worldAddVolume = bind(linker, dispatch, NativeAbi.Api.WORLD_ADD_VOLUME, ofInt(ADDRESS, ADDRESS));
        worldRemoveVolume = bind(linker, dispatch, NativeAbi.Api.WORLD_REMOVE_VOLUME, ofInt(ADDRESS, JAVA_LONG));
        worldCaptureSnapshot = bind(linker, dispatch, NativeAbi.Api.WORLD_CAPTURE_SNAPSHOT, ofInt(ADDRESS, ADDRESS));
        snapshotDestroy = bind(linker, dispatch, NativeAbi.Api.SNAPSHOT_DESTROY, ofVoid(ADDRESS));
        snapshotGetInfo = bind(linker, dispatch, NativeAbi.Api.SNAPSHOT_GET_INFO, ofInt(ADDRESS, ADDRESS));
        snapshotFindPath = bind(linker, dispatch, NativeAbi.Api.SNAPSHOT_FIND_PATH, ofInt(ADDRESS, ADDRESS, ADDRESS));
    }

    public MemorySegment worldCreate(MemorySegment config, Arena arena) {
        return this.context.outputHandle(worldCreate, "world", arena, config);
    }

    public void worldDestroy(MemorySegment handle) {
        voidCall(worldDestroy, handle);
    }

    public void worldAddVolume(MemorySegment world, MemorySegment volume) {
        this.context.check(intCall(worldAddVolume, world, volume));
    }

    public void worldRemoveVolume(MemorySegment world, long volume) {
        this.context.check(intCall(worldRemoveVolume, world, volume));
    }

    public MemorySegment worldCaptureSnapshot(MemorySegment world, Arena arena) {
        return this.context.outputHandle(worldCaptureSnapshot, "snapshot", arena, world);
    }

    public void snapshotDestroy(MemorySegment handle) {
        voidCall(snapshotDestroy, handle);
    }

    public void snapshotInfo(MemorySegment snapshot, MemorySegment output) {
        this.context.check(intCall(snapshotGetInfo, snapshot, output));
    }

    public MemorySegment snapshotFindPath(MemorySegment snapshot, MemorySegment query, Arena arena) {
        return this.context.outputHandle(snapshotFindPath, "path", arena, snapshot, query);
    }
}
