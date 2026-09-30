package fr.vriege.beyondthestar.internal.calls.incremental;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed incremental ABI adapter; execution remains native. */
public final class NativeIncrementalCalls {
    private final NativeCallContext context;
    private final MethodHandle incrementalCreate;
    private final MethodHandle incrementalDestroy;
    private final MethodHandle incrementalRefresh;
    private final MethodHandle incrementalFind;
    private final MethodHandle incrementalFlow;
    private final MethodHandle incrementalInfo;
    private final MethodHandle flowDestroy;
    private final MethodHandle flowInfo;
    private final MethodHandle flowCopyEntries;
    private final MethodHandle domainRoutesCreate;
    private final MethodHandle domainRoutesDestroy;
    private final MethodHandle domainRoutesClear;
    private final MethodHandle providerRoutesCopy;
    private final MethodHandle flowCopyPositions;
    private final MethodHandle providerRoutesSource;
    private final MethodHandle providerRoutesCreate;
    private final MethodHandle providerRoutesDestroy;
    private final MethodHandle providerRoutesFind;
    private final MethodHandle providerRoutesField;
    private final MethodHandle providerRoutesInfo;
    private final MethodHandle providerRoutesClear;
    private final MethodHandle domainRoutesProviderInfo;
    private final MethodHandle domainRoutesInfo;

    public NativeIncrementalCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        incrementalCreate = bind(linker, dispatch, NativeAbi.Api.INCREMENTAL_CREATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        incrementalDestroy = bind(linker, dispatch, NativeAbi.Api.INCREMENTAL_DESTROY, ofVoid(ADDRESS));
        incrementalRefresh =
                bind(linker, dispatch, NativeAbi.Api.INCREMENTAL_REFRESH, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        incrementalFind =
                bind(linker, dispatch, NativeAbi.Api.INCREMENTAL_FIND, ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        incrementalFlow = bind(linker, dispatch, NativeAbi.Api.INCREMENTAL_FLOW, ofInt(ADDRESS, ADDRESS));
        incrementalInfo = bind(linker, dispatch, NativeAbi.Api.INCREMENTAL_INFO, ofInt(ADDRESS, ADDRESS));
        flowDestroy = bind(linker, dispatch, NativeAbi.Api.FLOW_DESTROY, ofVoid(ADDRESS));
        flowInfo = bind(linker, dispatch, NativeAbi.Api.FLOW_INFO, ofInt(ADDRESS, ADDRESS));
        flowCopyEntries =
                bind(linker, dispatch, NativeAbi.Api.FLOW_COPY_ENTRIES, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        domainRoutesCreate =
                bind(linker, dispatch, NativeAbi.Api.DOMAIN_ROUTES_CREATE, ofInt(ADDRESS, JAVA_INT, ADDRESS));
        domainRoutesDestroy = bind(linker, dispatch, NativeAbi.Api.DOMAIN_ROUTES_DESTROY, ofVoid(ADDRESS));
        domainRoutesClear = bind(linker, dispatch, NativeAbi.Api.DOMAIN_ROUTES_CLEAR, ofInt(ADDRESS));
        providerRoutesCopy = bind(linker, dispatch, NativeAbi.Api.PROVIDER_ROUTES_COPY, ofInt(ADDRESS, ADDRESS));
        flowCopyPositions = bind(
                linker, dispatch, NativeAbi.Api.FLOW_COPY_POSITIONS, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        providerRoutesSource = bind(linker, dispatch, NativeAbi.Api.PROVIDER_ROUTES_SOURCE, ofInt(ADDRESS, ADDRESS));
        providerRoutesCreate = bind(
                linker, dispatch, NativeAbi.Api.PROVIDER_ROUTES_CREATE, ofInt(ADDRESS, ADDRESS, JAVA_INT, ADDRESS));
        providerRoutesDestroy =
                bind(linker, dispatch, NativeAbi.Api.PROVIDER_ROUTES_DESTROY, FunctionDescriptor.ofVoid(ADDRESS));
        providerRoutesFind =
                bind(linker, dispatch, NativeAbi.Api.PROVIDER_ROUTES_FIND, ofInt(ADDRESS, ADDRESS, ADDRESS));
        providerRoutesField =
                bind(linker, dispatch, NativeAbi.Api.PROVIDER_ROUTES_FIELD, ofInt(ADDRESS, ADDRESS, ADDRESS));
        providerRoutesInfo = bind(linker, dispatch, NativeAbi.Api.PROVIDER_ROUTES_INFO, ofInt(ADDRESS, ADDRESS));
        providerRoutesClear = bind(linker, dispatch, NativeAbi.Api.PROVIDER_ROUTES_CLEAR, ofInt(ADDRESS));
        domainRoutesProviderInfo =
                bind(linker, dispatch, NativeAbi.Api.DOMAIN_ROUTES_PROVIDER_INFO, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        domainRoutesInfo = bind(linker, dispatch, NativeAbi.Api.DOMAIN_ROUTES_INFO, ofInt(ADDRESS, ADDRESS));
    }

    public void incrementalCreate(MemorySegment graph, MemorySegment settings, MemorySegment output) {
        this.context.check(intCall(incrementalCreate, graph, settings, output));
    }

    public void incrementalDestroy(MemorySegment value) {
        voidCall(incrementalDestroy, value);
    }

    public void incrementalRefresh(MemorySegment value, long goal, MemorySegment info) {
        this.context.check(intCall(incrementalRefresh, value, goal, info));
    }

    public void incrementalFind(MemorySegment value, long start, MemorySegment route, MemorySegment info) {
        this.context.check(intCall(incrementalFind, value, start, route, info));
    }

    public void incrementalFlow(MemorySegment value, MemorySegment output) {
        this.context.check(intCall(incrementalFlow, value, output));
    }

    public void incrementalInfo(MemorySegment value, MemorySegment info) {
        this.context.check(intCall(incrementalInfo, value, info));
    }

    public void flowDestroy(MemorySegment value) {
        voidCall(flowDestroy, value);
    }

    public void flowInfo(MemorySegment value, MemorySegment info) {
        this.context.check(intCall(flowInfo, value, info));
    }

    public void flowCopyEntries(MemorySegment value, long first, long count, MemorySegment output) {
        this.context.check(intCall(flowCopyEntries, value, first, count, output));
    }

    public void providerRoutesCopy(MemorySegment a0, MemorySegment a1) {
        this.context.check(intCall(providerRoutesCopy, a0, a1));
    }

    public void flowCopyPositions(MemorySegment a0, long a1, long a2, MemorySegment a3) {
        this.context.check(intCall(flowCopyPositions, a0, a1, a2, a3));
    }

    public void providerRoutesSource(MemorySegment routes, MemorySegment provider) {
        this.context.check(intCall(providerRoutesSource, routes, provider));
    }

    public void providerRoutesCreate(MemorySegment a0, MemorySegment a1, int a2, MemorySegment a3) {
        this.context.check(intCall(providerRoutesCreate, a0, a1, a2, a3));
    }

    public void providerRoutesDestroy(MemorySegment a0) {
        voidCall(providerRoutesDestroy, a0);
    }

    public void providerRoutesFind(MemorySegment a0, MemorySegment a1, MemorySegment a2) {
        this.context.check(intCall(providerRoutesFind, a0, a1, a2));
    }

    public void providerRoutesField(MemorySegment a0, MemorySegment a1, MemorySegment a2) {
        this.context.check(intCall(providerRoutesField, a0, a1, a2));
    }

    public void providerRoutesInfo(MemorySegment a0, MemorySegment a1) {
        this.context.check(intCall(providerRoutesInfo, a0, a1));
    }

    public void providerRoutesClear(MemorySegment a0) {
        this.context.check(intCall(providerRoutesClear, a0));
    }

    public void domainRoutesProviderInfo(MemorySegment a0, long a1, MemorySegment a2) {
        this.context.check(intCall(domainRoutesProviderInfo, a0, a1, a2));
    }

    public void domainRoutesCreate(MemorySegment settings, int flow, MemorySegment output) {
        this.context.check(intCall(domainRoutesCreate, settings, flow, output));
    }

    public void domainRoutesDestroy(MemorySegment value) {
        voidCall(domainRoutesDestroy, value);
    }

    public void domainRoutesClear(MemorySegment value) {
        this.context.check(intCall(domainRoutesClear, value));
    }

    public void domainRoutesInfo(MemorySegment value, MemorySegment info) {
        this.context.check(intCall(domainRoutesInfo, value, info));
    }
}
