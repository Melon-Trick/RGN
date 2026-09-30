package fr.vriege.beyondthestar.internal.calls.ground;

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

/** Typed ground ABI adapter; execution remains native. */
public final class NativeGroundCalls {
    private final NativeCallContext context;
    private final MethodHandle groundCaptureProvider;
    private final MethodHandle groundCreate;
    private final MethodHandle groundDestroy;
    private final MethodHandle groundGetInfo;
    private final MethodHandle groundFindPath;
    private final MethodHandle groundCaptureDebug;
    private final MethodHandle groundDebugDestroy;
    private final MethodHandle groundDebugGetInfo;
    private final MethodHandle groundDebugGetTile;
    private final MethodHandle groundDebugGetPolygon;
    private final MethodHandle groundDebugGetLink;

    public NativeGroundCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        groundCaptureProvider = bind(linker, dispatch, NativeAbi.Api.GROUND_CAPTURE_PROVIDER, ofInt(ADDRESS, ADDRESS));
        groundCreate = bind(
                linker, dispatch, NativeAbi.Api.GROUND_CREATE, ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS));
        groundDestroy = bind(linker, dispatch, NativeAbi.Api.GROUND_DESTROY, ofVoid(ADDRESS));
        groundGetInfo = bind(linker, dispatch, NativeAbi.Api.GROUND_GET_INFO, ofInt(ADDRESS, ADDRESS));
        groundFindPath = bind(linker, dispatch, NativeAbi.Api.GROUND_FIND_PATH, ofInt(ADDRESS, ADDRESS, ADDRESS));
        groundCaptureDebug = bind(linker, dispatch, NativeAbi.Api.GROUND_CAPTURE_DEBUG, ofInt(ADDRESS, ADDRESS));
        groundDebugDestroy = bind(linker, dispatch, NativeAbi.Api.GROUND_DEBUG_DESTROY, ofVoid(ADDRESS));
        groundDebugGetInfo = bind(linker, dispatch, NativeAbi.Api.GROUND_DEBUG_GET_INFO, ofInt(ADDRESS, ADDRESS));
        groundDebugGetTile =
                bind(linker, dispatch, NativeAbi.Api.GROUND_DEBUG_GET_TILE, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        groundDebugGetPolygon =
                bind(linker, dispatch, NativeAbi.Api.GROUND_DEBUG_GET_POLYGON, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        groundDebugGetLink =
                bind(linker, dispatch, NativeAbi.Api.GROUND_DEBUG_GET_LINK, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
    }

    public MemorySegment groundCaptureProvider(MemorySegment value, Arena arena) {
        return this.context.outputHandle(groundCaptureProvider, "ground_capture_provider", arena, value);
    }

    public MemorySegment groundCreate(
            MemorySegment triangles, long triangleCount, MemorySegment bounds, MemorySegment config, Arena arena) {
        return this.context.outputHandle(
                groundCreate, "ground navigation", arena, triangles, triangleCount, bounds, config);
    }

    public void groundDestroy(MemorySegment handle) {
        voidCall(groundDestroy, handle);
    }

    public void groundInfo(MemorySegment ground, MemorySegment output) {
        this.context.check(intCall(groundGetInfo, ground, output));
    }

    public MemorySegment groundFindPath(MemorySegment ground, MemorySegment query, Arena arena) {
        return this.context.outputHandle(groundFindPath, "path", arena, ground, query);
    }

    public MemorySegment groundCaptureDebug(MemorySegment ground, Arena arena) {
        return this.context.outputHandle(groundCaptureDebug, "ground debug snapshot", arena, ground);
    }

    public void groundDebugDestroy(MemorySegment snapshot) {
        voidCall(groundDebugDestroy, snapshot);
    }

    public void groundDebugInfo(MemorySegment snapshot, MemorySegment output) {
        this.context.check(intCall(groundDebugGetInfo, snapshot, output));
    }

    public void groundDebugTile(MemorySegment snapshot, long index, MemorySegment output) {
        this.context.check(intCall(groundDebugGetTile, snapshot, index, output));
    }

    public void groundDebugPolygon(MemorySegment snapshot, long index, MemorySegment output) {
        this.context.check(intCall(groundDebugGetPolygon, snapshot, index, output));
    }

    public void groundDebugLink(MemorySegment snapshot, long index, MemorySegment output) {
        this.context.check(intCall(groundDebugGetLink, snapshot, index, output));
    }
}
