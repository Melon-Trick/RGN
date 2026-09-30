package fr.vriege.beyondthestar.internal.calls.mapf;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed mapf ABI adapter; execution remains native. */
public final class NativeMapfCalls {
    private final NativeCallContext context;
    private final MethodHandle mapfCopySteps;
    private final MethodHandle mapfCreate;
    private final MethodHandle mapfDestroy;
    private final MethodHandle mapfAdd;
    private final MethodHandle mapfExecute;
    private final MethodHandle mapfCancel;
    private final MethodHandle mapfInfo;
    private final MethodHandle mapfRouteInfo;
    private final MethodHandle mapfCopyPoints;

    public NativeMapfCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        mapfCopySteps = bind(
                linker,
                dispatch,
                NativeAbi.Api.MAPF_COPY_STEPS,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_LONG, ADDRESS));
        mapfCreate = bind(linker, dispatch, NativeAbi.Api.MAPF_CREATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        mapfDestroy = bind(linker, dispatch, NativeAbi.Api.MAPF_DESTROY, ofVoid(ADDRESS));
        mapfAdd = bind(linker, dispatch, NativeAbi.Api.MAPF_ADD, ofInt(ADDRESS, ADDRESS));
        mapfExecute = bind(linker, dispatch, NativeAbi.Api.MAPF_EXECUTE, ofInt(ADDRESS, JAVA_DOUBLE));
        mapfCancel = bind(linker, dispatch, NativeAbi.Api.MAPF_CANCEL, ofVoid(ADDRESS));
        mapfInfo = bind(linker, dispatch, NativeAbi.Api.MAPF_INFO, ofInt(ADDRESS, ADDRESS));
        mapfRouteInfo = bind(linker, dispatch, NativeAbi.Api.MAPF_ROUTE_INFO, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        mapfCopyPoints = bind(
                linker,
                dispatch,
                NativeAbi.Api.MAPF_COPY_POINTS,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_LONG, ADDRESS));
    }

    public void mapfCopySteps(MemorySegment value, long route, long first, long count, MemorySegment output) {
        this.context.check(intCall(mapfCopySteps, value, route, first, count, output));
    }

    public void mapfCreate(MemorySegment graph, MemorySegment settings, MemorySegment output) {
        this.context.check(intCall(mapfCreate, graph, settings, output));
    }

    public void mapfDestroy(MemorySegment value) {
        voidCall(mapfDestroy, value);
    }

    public void mapfAdd(MemorySegment value, MemorySegment agent) {
        this.context.check(intCall(mapfAdd, value, agent));
    }

    public void mapfExecute(MemorySegment value, double timeoutSeconds) {
        this.context.check(intCall(mapfExecute, value, timeoutSeconds));
    }

    public void mapfCancel(MemorySegment value) {
        voidCall(mapfCancel, value);
    }

    public void mapfInfo(MemorySegment value, MemorySegment info) {
        this.context.check(intCall(mapfInfo, value, info));
    }

    public void mapfRouteInfo(MemorySegment value, long route, MemorySegment info) {
        this.context.check(intCall(mapfRouteInfo, value, route, info));
    }

    public void mapfCopyPoints(MemorySegment value, long route, long first, long count, MemorySegment output) {
        this.context.check(intCall(mapfCopyPoints, value, route, first, count, output));
    }
}
