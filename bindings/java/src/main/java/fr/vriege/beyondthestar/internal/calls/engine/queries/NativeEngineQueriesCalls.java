package fr.vriege.beyondthestar.internal.calls.engine.queries;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.longCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofLong;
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

/** Typed engineQueries ABI adapter; execution remains native. */
public final class NativeEngineQueriesCalls {
    private final NativeCallContext context;
    private final MethodHandle engineQueryCapabilities;
    private final MethodHandle engineInspect;
    private final MethodHandle engineNavigate;
    private final MethodHandle engineNavigateQuery;
    private final MethodHandle engineNavigateAsync;
    private final MethodHandle engineNavigateThrough;
    private final MethodHandle engineAppendDestination;
    private final MethodHandle engineRequestDestroy;
    private final MethodHandle engineRequestId;
    private final MethodHandle engineRequestState;
    private final MethodHandle engineRequestCancel;
    private final MethodHandle engineRequestWait;
    private final MethodHandle engineRequestGetResult;

    public NativeEngineQueriesCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        engineQueryCapabilities =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_QUERY_CAPABILITIES, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineInspect = bind(linker, dispatch, NativeAbi.Api.ENGINE_INSPECT, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        engineNavigate = bind(
                linker, dispatch, NativeAbi.Api.ENGINE_NAVIGATE, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        engineNavigateQuery =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_NAVIGATE_QUERY, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        engineNavigateAsync = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_NAVIGATE_ASYNC,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        engineNavigateThrough = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_NAVIGATE_THROUGH,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        engineAppendDestination =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_APPEND_DESTINATION, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineRequestDestroy = bind(linker, dispatch, NativeAbi.Api.ENGINE_REQUEST_DESTROY, ofVoid(ADDRESS));
        engineRequestId = bind(linker, dispatch, NativeAbi.Api.ENGINE_REQUEST_ID, ofLong(ADDRESS));
        engineRequestState = bind(linker, dispatch, NativeAbi.Api.ENGINE_REQUEST_STATE, ofInt(ADDRESS));
        engineRequestCancel = bind(linker, dispatch, NativeAbi.Api.ENGINE_REQUEST_CANCEL, ofInt(ADDRESS));
        engineRequestWait = bind(linker, dispatch, NativeAbi.Api.ENGINE_REQUEST_WAIT, ofInt(ADDRESS, JAVA_LONG));
        engineRequestGetResult =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_REQUEST_GET_RESULT, ofInt(ADDRESS, ADDRESS));
    }

    public void engineQueryCapabilities(MemorySegment engine, MemorySegment region, MemorySegment output) {
        this.context.check(intCall(engineQueryCapabilities, engine, region, output));
    }

    public MemorySegment engineInspect(
            MemorySegment engine, MemorySegment region, MemorySegment settings, Arena arena) {
        return this.context.outputHandle(engineInspect, "region inspection", arena, engine, region, settings);
    }

    public void engineNavigate(
            MemorySegment engine,
            MemorySegment agent,
            MemorySegment currentPosition,
            MemorySegment destination,
            MemorySegment outputStart) {
        this.context.check(intCall(engineNavigate, engine, agent, currentPosition, destination, outputStart));
    }

    public void engineNavigateQuery(
            MemorySegment engine, MemorySegment agent, MemorySegment query, MemorySegment outputStart) {
        this.context.check(intCall(engineNavigateQuery, engine, agent, query, outputStart));
    }

    public MemorySegment engineNavigateAsync(
            MemorySegment engine,
            MemorySegment agent,
            MemorySegment currentPosition,
            MemorySegment destination,
            Arena arena) {
        return this.context.outputHandle(
                engineNavigateAsync, "Engine request", arena, engine, agent, currentPosition, destination);
    }

    public void engineNavigateThrough(
            MemorySegment engine,
            MemorySegment agent,
            MemorySegment currentPosition,
            MemorySegment destinations,
            long destinationCount,
            MemorySegment outputStart) {
        this.context.check(intCall(
                engineNavigateThrough, engine, agent, currentPosition, destinations, destinationCount, outputStart));
    }

    public void engineAppendDestination(MemorySegment engine, MemorySegment agent, MemorySegment destination) {
        this.context.check(intCall(engineAppendDestination, engine, agent, destination));
    }

    public void engineRequestDestroy(MemorySegment request) {
        voidCall(engineRequestDestroy, request);
    }

    public long engineRequestId(MemorySegment request) {
        return longCall(engineRequestId, request);
    }

    public int engineRequestState(MemorySegment request) {
        return intCall(engineRequestState, request);
    }

    public int engineRequestCancel(MemorySegment request) {
        return intCall(engineRequestCancel, request);
    }

    public int engineRequestWait(MemorySegment request, long timeoutMilliseconds) {
        return intCall(engineRequestWait, request, timeoutMilliseconds);
    }

    public void engineRequestResult(MemorySegment request, MemorySegment outputStart) {
        this.context.check(intCall(engineRequestGetResult, request, outputStart));
    }
}
