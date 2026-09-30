package fr.vriege.beyondthestar.internal.calls.resolution;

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

/** Typed resolution ABI adapter; execution remains native. */
public final class NativeResolutionCalls {
    private final NativeCallContext context;
    private final MethodHandle resolutionCreate;
    private final MethodHandle resolutionDestroy;
    private final MethodHandle resolutionBuild;
    private final MethodHandle resolutionFindPath;
    private final MethodHandle resolutionClear;
    private final MethodHandle resolutionInfo;
    private final MethodHandle resolutionRegion;
    private final MethodHandle resolutionProvider;
    private final MethodHandle resolutionProviderAt;

    public NativeResolutionCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        resolutionCreate = bind(linker, dispatch, NativeAbi.Api.RESOLUTION_CREATE, ofInt(ADDRESS));
        resolutionDestroy = bind(linker, dispatch, NativeAbi.Api.RESOLUTION_DESTROY, ofVoid(ADDRESS));
        resolutionBuild = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESOLUTION_BUILD,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        resolutionFindPath =
                bind(linker, dispatch, NativeAbi.Api.RESOLUTION_FIND_PATH, ofInt(ADDRESS, ADDRESS, ADDRESS));
        resolutionClear = bind(linker, dispatch, NativeAbi.Api.RESOLUTION_CLEAR, ofInt(ADDRESS));
        resolutionInfo = bind(linker, dispatch, NativeAbi.Api.RESOLUTION_INFO, ofInt(ADDRESS, ADDRESS));
        resolutionRegion = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESOLUTION_REGION,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, JAVA_LONG));
        resolutionProvider =
                bind(linker, dispatch, NativeAbi.Api.RESOLUTION_PROVIDER, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        resolutionProviderAt =
                bind(linker, dispatch, NativeAbi.Api.RESOLUTION_PROVIDER_AT, ofInt(ADDRESS, ADDRESS, ADDRESS));
    }

    public MemorySegment resolutionCreate(Arena arena) {
        return this.context.outputHandle(resolutionCreate, "resolution_create", arena);
    }

    public void resolutionDestroy(MemorySegment value) {
        voidCall(resolutionDestroy, value);
    }

    public void resolutionBuild(
            MemorySegment value,
            MemorySegment triangles,
            long triangleCount,
            MemorySegment regions,
            long regionCount,
            MemorySegment settings,
            MemorySegment result) {
        this.context.check(
                intCall(resolutionBuild, value, triangles, triangleCount, regions, regionCount, settings, result));
    }

    public MemorySegment resolutionFindPath(MemorySegment value, MemorySegment query, Arena arena) {
        return NativeCallbackOwner.invoke(
                () -> this.context.outputHandle(resolutionFindPath, "resolution_find_path", arena, value, query));
    }

    public void resolutionClear(MemorySegment value) {
        this.context.check(intCall(resolutionClear, value));
    }

    public void resolutionInfo(MemorySegment value, MemorySegment output) {
        this.context.check(intCall(resolutionInfo, value, output));
    }

    public void resolutionRegion(
            MemorySegment value, long index, MemorySegment output, MemorySegment name, long capacity) {
        this.context.check(intCall(resolutionRegion, value, index, output, name, capacity));
    }

    public MemorySegment resolutionProvider(MemorySegment value, long index, Arena arena) {
        return this.context.outputHandle(resolutionProvider, "resolution_provider", arena, value, index);
    }

    public MemorySegment resolutionProviderAt(MemorySegment value, MemorySegment point, Arena arena) {
        return this.context.outputHandle(resolutionProviderAt, "resolution_provider_at", arena, value, point);
    }
}
