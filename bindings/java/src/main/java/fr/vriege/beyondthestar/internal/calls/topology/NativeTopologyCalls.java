package fr.vriege.beyondthestar.internal.calls.topology;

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

/** Typed topology ABI adapter; execution remains native. */
public final class NativeTopologyCalls {
    private final NativeCallContext context;
    private final MethodHandle connectivityCreate;
    private final MethodHandle connectivityDestroy;
    private final MethodHandle connectivityRebuild;
    private final MethodHandle connectivityClear;
    private final MethodHandle connectivityGetInfo;
    private final MethodHandle connectivityCopyNodes;
    private final MethodHandle connectivityCopyPortals;
    private final MethodHandle connectivityRouteNodes;
    private final MethodHandle connectivityRoutePoints;
    private final MethodHandle coarseRouteDestroy;
    private final MethodHandle coarseRouteGetInfo;
    private final MethodHandle coarseRouteCopyNodes;
    private final MethodHandle coarseRouteCopyPortals;

    public NativeTopologyCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        connectivityCreate = bind(linker, dispatch, NativeAbi.Api.CONNECTIVITY_CREATE, ofInt(ADDRESS));
        connectivityDestroy = bind(linker, dispatch, NativeAbi.Api.CONNECTIVITY_DESTROY, ofVoid(ADDRESS));
        connectivityRebuild = bind(linker, dispatch, NativeAbi.Api.CONNECTIVITY_REBUILD, ofInt(ADDRESS, ADDRESS));
        connectivityClear = bind(linker, dispatch, NativeAbi.Api.CONNECTIVITY_CLEAR, ofInt(ADDRESS));
        connectivityGetInfo = bind(linker, dispatch, NativeAbi.Api.CONNECTIVITY_GET_INFO, ofInt(ADDRESS, ADDRESS));
        connectivityCopyNodes = bind(
                linker, dispatch, NativeAbi.Api.CONNECTIVITY_COPY_NODES, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        connectivityCopyPortals = bind(
                linker,
                dispatch,
                NativeAbi.Api.CONNECTIVITY_COPY_PORTALS,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        connectivityRouteNodes = bind(
                linker,
                dispatch,
                NativeAbi.Api.CONNECTIVITY_ROUTE_NODES,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        connectivityRoutePoints = bind(
                linker, dispatch, NativeAbi.Api.CONNECTIVITY_ROUTE_POINTS, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        coarseRouteDestroy = bind(linker, dispatch, NativeAbi.Api.COARSE_ROUTE_DESTROY, ofVoid(ADDRESS));
        coarseRouteGetInfo = bind(linker, dispatch, NativeAbi.Api.COARSE_ROUTE_GET_INFO, ofInt(ADDRESS, ADDRESS));
        coarseRouteCopyNodes = bind(
                linker, dispatch, NativeAbi.Api.COARSE_ROUTE_COPY_NODES, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        coarseRouteCopyPortals = bind(
                linker,
                dispatch,
                NativeAbi.Api.COARSE_ROUTE_COPY_PORTALS,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
    }

    public MemorySegment connectivityCreate(Arena arena) {
        return this.context.outputHandle(connectivityCreate, "coarse topology", arena);
    }

    public void connectivityDestroy(MemorySegment a0) {
        voidCall(connectivityDestroy, a0);
    }

    public void connectivityRebuild(MemorySegment a0, MemorySegment a1) {
        this.context.check(intCall(connectivityRebuild, a0, a1));
    }

    public void connectivityClear(MemorySegment a0) {
        this.context.check(intCall(connectivityClear, a0));
    }

    public void connectivityGetInfo(MemorySegment a0, MemorySegment a1) {
        this.context.check(intCall(connectivityGetInfo, a0, a1));
    }

    public void connectivityCopyNodes(MemorySegment a0, long a1, long a2, MemorySegment a3) {
        this.context.check(intCall(connectivityCopyNodes, a0, a1, a2, a3));
    }

    public void connectivityCopyPortals(MemorySegment a0, long a1, long a2, MemorySegment a3) {
        this.context.check(intCall(connectivityCopyPortals, a0, a1, a2, a3));
    }

    public MemorySegment connectivityRouteNodes(MemorySegment a0, long a1, long a2, Arena arena) {
        return this.context.outputHandle(connectivityRouteNodes, "coarse topology", arena, a0, a1, a2);
    }

    public MemorySegment connectivityRoutePoints(MemorySegment a0, MemorySegment a1, MemorySegment a2, Arena arena) {
        return this.context.outputHandle(connectivityRoutePoints, "coarse topology", arena, a0, a1, a2);
    }

    public void coarseRouteDestroy(MemorySegment a0) {
        voidCall(coarseRouteDestroy, a0);
    }

    public void coarseRouteGetInfo(MemorySegment a0, MemorySegment a1) {
        this.context.check(intCall(coarseRouteGetInfo, a0, a1));
    }

    public void coarseRouteCopyNodes(MemorySegment a0, long a1, long a2, MemorySegment a3) {
        this.context.check(intCall(coarseRouteCopyNodes, a0, a1, a2, a3));
    }

    public void coarseRouteCopyPortals(MemorySegment a0, long a1, long a2, MemorySegment a3) {
        this.context.check(intCall(coarseRouteCopyPortals, a0, a1, a2, a3));
    }
}
