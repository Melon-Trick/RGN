package fr.vriege.beyondthestar.internal.calls.provider;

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

/** Typed provider ABI adapter; execution remains native. */
public final class NativeProviderCalls {
    private final NativeCallContext context;
    private final MethodHandle replanDestroy;
    private final MethodHandle replanInfo;
    private final MethodHandle replanPath;
    private final MethodHandle replanMessage;
    private final MethodHandle providerInfo;
    private final MethodHandle providerQueryCapabilities;
    private final MethodHandle providerInspect;
    private final MethodHandle providerCaptureConstraint;
    private final MethodHandle providerEstimate;
    private final MethodHandle estimateDestroy;
    private final MethodHandle estimateInfo;
    private final MethodHandle estimatePath;
    private final MethodHandle estimateMessage;
    private final MethodHandle providerVolumeView;
    private final MethodHandle providerCreate;
    private final MethodHandle providerDestroy;
    private final MethodHandle providerFindPath;
    private final MethodHandle queryCapabilities;

    public NativeProviderCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        replanDestroy = bind(linker, dispatch, NativeAbi.Api.REPLAN_DESTROY, ofVoid(ADDRESS));
        replanInfo = bind(linker, dispatch, NativeAbi.Api.REPLAN_INFO, ofInt(ADDRESS, ADDRESS));
        replanPath = bind(linker, dispatch, NativeAbi.Api.REPLAN_PATH, ofInt(ADDRESS, ADDRESS));
        replanMessage =
                bind(linker, dispatch, NativeAbi.Api.REPLAN_MESSAGE, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        providerInfo = bind(linker, dispatch, NativeAbi.Api.PROVIDER_INFO, ofInt(ADDRESS, ADDRESS));
        providerQueryCapabilities =
                bind(linker, dispatch, NativeAbi.Api.PROVIDER_QUERY_CAPABILITIES, ofInt(ADDRESS, ADDRESS));
        providerInspect = bind(linker, dispatch, NativeAbi.Api.PROVIDER_INSPECT, ofInt(ADDRESS, ADDRESS, ADDRESS));
        providerCaptureConstraint =
                bind(linker, dispatch, NativeAbi.Api.PROVIDER_CAPTURE_CONSTRAINT, ofInt(ADDRESS, ADDRESS, ADDRESS));
        providerEstimate = bind(linker, dispatch, NativeAbi.Api.PROVIDER_ESTIMATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        estimateDestroy = bind(linker, dispatch, NativeAbi.Api.ESTIMATE_DESTROY, ofVoid(ADDRESS));
        estimateInfo = bind(linker, dispatch, NativeAbi.Api.ESTIMATE_INFO, ofInt(ADDRESS, ADDRESS));
        estimatePath = bind(linker, dispatch, NativeAbi.Api.ESTIMATE_PATH, ofInt(ADDRESS, ADDRESS));
        estimateMessage =
                bind(linker, dispatch, NativeAbi.Api.ESTIMATE_MESSAGE, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        providerVolumeView = bind(linker, dispatch, NativeAbi.Api.PROVIDER_VOLUME_VIEW, ofInt(ADDRESS, ADDRESS));
        providerCreate = bind(linker, dispatch, NativeAbi.Api.PROVIDER_CREATE, ofInt(ADDRESS, ADDRESS));
        providerDestroy = bind(linker, dispatch, NativeAbi.Api.PROVIDER_DESTROY, ofVoid(ADDRESS));
        providerFindPath = bind(linker, dispatch, NativeAbi.Api.PROVIDER_FIND_PATH, ofInt(ADDRESS, ADDRESS, ADDRESS));
        queryCapabilities = bind(linker, dispatch, NativeAbi.Api.QUERY_CAPABILITIES, ofInt(JAVA_LONG, ADDRESS));
    }

    public void replanDestroy(MemorySegment value) {
        voidCall(replanDestroy, value);
    }

    public void replanInfo(MemorySegment value, MemorySegment output) {
        this.context.check(intCall(replanInfo, value, output));
    }

    public MemorySegment replanPath(MemorySegment value, Arena arena) {
        return this.context.outputHandle(replanPath, "replan_path", arena, value);
    }

    public void replanMessage(MemorySegment value, MemorySegment output, long capacity, MemorySegment count) {
        this.context.check(intCall(replanMessage, value, output, capacity, count));
    }

    public void providerInfo(MemorySegment value, MemorySegment output) {
        this.context.check(intCall(providerInfo, value, output));
    }

    public void providerQueryCapabilities(MemorySegment value, MemorySegment output) {
        this.context.check(intCall(providerQueryCapabilities, value, output));
    }

    public MemorySegment providerInspect(MemorySegment value, MemorySegment settings, Arena arena) {
        return this.context.outputHandle(providerInspect, "provider_inspect", arena, value, settings);
    }

    public MemorySegment providerCaptureConstraint(MemorySegment value, MemorySegment path, Arena arena) {
        return this.context.outputHandle(providerCaptureConstraint, "provider_capture_constraint", arena, value, path);
    }

    public MemorySegment providerEstimate(MemorySegment value, MemorySegment query, Arena arena) {
        return this.context.outputHandle(providerEstimate, "provider_estimate", arena, value, query);
    }

    public void estimateDestroy(MemorySegment value) {
        voidCall(estimateDestroy, value);
    }

    public void estimateInfo(MemorySegment value, MemorySegment output) {
        this.context.check(intCall(estimateInfo, value, output));
    }

    public MemorySegment estimatePath(MemorySegment value, Arena arena) {
        return this.context.outputHandle(estimatePath, "estimate_path", arena, value);
    }

    public void estimateMessage(MemorySegment value, MemorySegment output, long capacity, MemorySegment count) {
        this.context.check(intCall(estimateMessage, value, output, capacity, count));
    }

    public void providerVolumeView(MemorySegment provider, MemorySegment output) {
        this.context.check(intCall(providerVolumeView, provider, output));
    }

    public MemorySegment providerCreate(MemorySegment settings, Arena arena) {
        return this.context.outputHandle(providerCreate, "provider", arena, settings);
    }

    public void providerDestroy(MemorySegment handle) {
        voidCall(providerDestroy, handle);
    }

    public MemorySegment providerFindPath(MemorySegment handle, MemorySegment query, Arena arena) {
        return NativeCallbackOwner.invoke(
                () -> this.context.outputHandle(providerFindPath, "path", arena, handle, query));
    }

    public void queryCapabilities(long domain, MemorySegment output) {
        this.context.check(intCall(queryCapabilities, domain, output));
    }
}
