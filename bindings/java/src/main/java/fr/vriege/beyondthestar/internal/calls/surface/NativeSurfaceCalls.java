package fr.vriege.beyondthestar.internal.calls.surface;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed surface ABI adapter; execution remains native. */
public final class NativeSurfaceCalls {
    private final NativeCallContext context;
    private final MethodHandle surfaceStreamingResidency;
    private final MethodHandle surfaceStreamingResidencyHint;
    private final MethodHandle surfaceStreamingInvokerVelocity;
    private final MethodHandle surfaceStreamingCreate;
    private final MethodHandle surfaceStreamingDestroy;
    private final MethodHandle surfaceStreamingRegister;
    private final MethodHandle surfaceStreamingUnregister;
    private final MethodHandle surfaceStreamingAddInvoker;
    private final MethodHandle surfaceStreamingUpdateInvoker;
    private final MethodHandle surfaceStreamingRemoveInvoker;
    private final MethodHandle surfaceStreamingUpdate;
    private final MethodHandle surfaceStreamingClear;
    private final MethodHandle surfaceStreamingRebuild;
    private final MethodHandle surfaceStreamingFindPath;
    private final MethodHandle surfaceStreamingProject;
    private final MethodHandle surfaceStreamingTile;
    private final MethodHandle surfaceStreamingStats;
    private final MethodHandle surfaceLoadComplete;

    public NativeSurfaceCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        surfaceStreamingResidency =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_RESIDENCY, ofInt(ADDRESS, ADDRESS));
        surfaceStreamingResidencyHint = bind(
                linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_RESIDENCY_HINT, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        surfaceStreamingInvokerVelocity = bind(
                linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_INVOKER_VELOCITY, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        surfaceStreamingCreate =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_CREATE, ofInt(ADDRESS, ADDRESS));
        surfaceStreamingDestroy = bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_DESTROY, ofVoid(ADDRESS));
        surfaceStreamingRegister =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_REGISTER, ofInt(ADDRESS, ADDRESS));
        surfaceStreamingUnregister =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_UNREGISTER, ofInt(ADDRESS, JAVA_LONG));
        surfaceStreamingAddInvoker =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_ADD_INVOKER, ofInt(ADDRESS, ADDRESS, ADDRESS));
        surfaceStreamingUpdateInvoker =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_UPDATE_INVOKER, ofInt(ADDRESS, ADDRESS));
        surfaceStreamingRemoveInvoker =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_REMOVE_INVOKER, ofInt(ADDRESS, JAVA_LONG));
        surfaceStreamingUpdate = bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_UPDATE, ofInt(ADDRESS));
        surfaceStreamingClear = bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_CLEAR, ofInt(ADDRESS));
        surfaceStreamingRebuild = bind(
                linker,
                dispatch,
                NativeAbi.Api.SURFACE_STREAMING_REBUILD,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG));
        surfaceStreamingFindPath =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_FIND_PATH, ofInt(ADDRESS, ADDRESS, ADDRESS));
        surfaceStreamingProject =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_PROJECT, ofInt(ADDRESS, ADDRESS, ADDRESS));
        surfaceStreamingTile =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_TILE, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        surfaceStreamingStats = bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_STATS, ofInt(ADDRESS, ADDRESS));
        surfaceLoadComplete =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_LOAD_COMPLETE, ofInt(ADDRESS, ADDRESS, JAVA_LONG));
    }

    public MemorySegment surfaceStreamingCreate(MemorySegment settings, Arena arena) {
        return this.context.outputHandle(surfaceStreamingCreate, "surface_streaming_create", arena, settings);
    }

    public void surfaceStreamingDestroy(MemorySegment stream) {
        voidCall(surfaceStreamingDestroy, stream);
    }

    public void surfaceStreamingRegister(MemorySegment stream, MemorySegment settings) {
        this.context.check(intCall(surfaceStreamingRegister, stream, settings));
    }

    public void surfaceStreamingUnregister(MemorySegment stream, long id) {
        this.context.check(intCall(surfaceStreamingUnregister, stream, id));
    }

    public long surfaceStreamingAddInvoker(MemorySegment stream, MemorySegment invoker, Arena arena) {
        return this.context.invokerId(surfaceStreamingAddInvoker, stream, invoker, arena);
    }

    public void surfaceStreamingUpdateInvoker(MemorySegment stream, MemorySegment invoker) {
        this.context.check(intCall(surfaceStreamingUpdateInvoker, stream, invoker));
    }

    public void surfaceStreamingRemoveInvoker(MemorySegment stream, long id) {
        this.context.check(intCall(surfaceStreamingRemoveInvoker, stream, id));
    }

    public void surfaceStreamingUpdate(MemorySegment stream) {
        NativeCallbackOwner.invokeChecked(() -> {
            this.context.check(intCall(surfaceStreamingUpdate, stream));
            return null;
        });
    }

    public void surfaceStreamingClear(MemorySegment stream) {
        this.context.check(intCall(surfaceStreamingClear, stream));
    }

    public void surfaceStreamingRebuild(MemorySegment stream, long id, MemorySegment triangles, long count) {
        this.context.check(intCall(surfaceStreamingRebuild, stream, id, triangles, count));
    }

    public MemorySegment surfaceStreamingFindPath(MemorySegment stream, MemorySegment query, Arena arena) {
        return NativeCallbackOwner.invoke(() -> this.context.outputHandle(
                surfaceStreamingFindPath, "surface_streaming_find_path", arena, stream, query));
    }

    public void surfaceStreamingProject(MemorySegment stream, MemorySegment point, MemorySegment output) {
        this.context.check(intCall(surfaceStreamingProject, stream, point, output));
    }

    public MemorySegment surfaceStreamingTile(MemorySegment stream, long id, Arena arena) {
        return this.context.outputHandle(surfaceStreamingTile, "surface_streaming_tile", arena, stream, id);
    }

    public void surfaceStreamingStats(MemorySegment stream, MemorySegment output) {
        this.context.check(intCall(surfaceStreamingStats, stream, output));
    }

    public void surfaceLoadComplete(MemorySegment request, MemorySegment triangles, long count) {
        this.context.check(intCall(surfaceLoadComplete, request, triangles, count));
    }

    public void surfaceStreamingResidency(MemorySegment owner, MemorySegment data) {
        this.context.check(intCall(surfaceStreamingResidency, owner, data));
    }

    public void surfaceStreamingResidencyHint(MemorySegment owner, long id, MemorySegment data) {
        this.context.check(intCall(surfaceStreamingResidencyHint, owner, id, data));
    }

    public void surfaceStreamingInvokerVelocity(MemorySegment owner, long id, MemorySegment data) {
        this.context.check(intCall(surfaceStreamingInvokerVelocity, owner, id, data));
    }
}
