package fr.vriege.beyondthestar.internal.calls.planner;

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
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed planner ABI adapter; execution remains native. */
public final class NativePlannerCalls {
    private final NativeCallContext context;
    private final MethodHandle plannerBuiltin;
    private final MethodHandle plannerCreate;
    private final MethodHandle plannerDestroy;
    private final MethodHandle plannerFindPath;
    private final MethodHandle plannerGetAlgorithm;
    private final MethodHandle plannerCopyName;
    private final MethodHandle plannerRegistryCreate;
    private final MethodHandle plannerRegistryDestroy;
    private final MethodHandle plannerRegistryRegister;
    private final MethodHandle plannerRegistryUnregister;
    private final MethodHandle plannerRegistryResolve;
    private final MethodHandle plannerRegistryContains;
    private final MethodHandle plannerRegistryGetCount;
    private final MethodHandle plannerRegistryClear;
    private final MethodHandle pipelineCreate;
    private final MethodHandle pipelineDestroy;
    private final MethodHandle pipelineFindPath;
    private final MethodHandle plannerRegistryCreateWithEvents;

    public NativePlannerCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        plannerBuiltin = bind(linker, dispatch, NativeAbi.Api.PLANNER_BUILTIN, ofInt(JAVA_INT, ADDRESS));
        plannerCreate = bind(linker, dispatch, NativeAbi.Api.PLANNER_CREATE, ofInt(ADDRESS, ADDRESS));
        plannerDestroy = bind(linker, dispatch, NativeAbi.Api.PLANNER_DESTROY, ofVoid(ADDRESS));
        plannerFindPath =
                bind(linker, dispatch, NativeAbi.Api.PLANNER_FIND_PATH, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        plannerGetAlgorithm = bind(linker, dispatch, NativeAbi.Api.PLANNER_GET_ALGORITHM, ofInt(ADDRESS, ADDRESS));
        plannerCopyName =
                bind(linker, dispatch, NativeAbi.Api.PLANNER_COPY_NAME, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        plannerRegistryCreate = bind(linker, dispatch, NativeAbi.Api.PLANNER_REGISTRY_CREATE, ofInt(ADDRESS));
        plannerRegistryDestroy = bind(linker, dispatch, NativeAbi.Api.PLANNER_REGISTRY_DESTROY, ofVoid(ADDRESS));
        plannerRegistryRegister =
                bind(linker, dispatch, NativeAbi.Api.PLANNER_REGISTRY_REGISTER, ofInt(ADDRESS, ADDRESS, ADDRESS));
        plannerRegistryUnregister =
                bind(linker, dispatch, NativeAbi.Api.PLANNER_REGISTRY_UNREGISTER, ofInt(ADDRESS, JAVA_LONG));
        plannerRegistryResolve =
                bind(linker, dispatch, NativeAbi.Api.PLANNER_REGISTRY_RESOLVE, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        plannerRegistryContains =
                bind(linker, dispatch, NativeAbi.Api.PLANNER_REGISTRY_CONTAINS, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        plannerRegistryGetCount =
                bind(linker, dispatch, NativeAbi.Api.PLANNER_REGISTRY_GET_COUNT, ofInt(ADDRESS, ADDRESS));
        plannerRegistryClear = bind(linker, dispatch, NativeAbi.Api.PLANNER_REGISTRY_CLEAR, ofInt(ADDRESS));
        pipelineCreate = bind(linker, dispatch, NativeAbi.Api.PIPELINE_CREATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        pipelineDestroy = bind(linker, dispatch, NativeAbi.Api.PIPELINE_DESTROY, ofVoid(ADDRESS));
        pipelineFindPath = bind(
                linker, dispatch, NativeAbi.Api.PIPELINE_FIND_PATH, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        plannerRegistryCreateWithEvents =
                bind(linker, dispatch, NativeAbi.Api.PLANNER_REGISTRY_CREATE_WITH_EVENTS, ofInt(ADDRESS, ADDRESS));
    }

    public MemorySegment plannerBuiltin(int algorithm, Arena arena) {
        return this.context.outputHandle(plannerBuiltin, "planner", arena, algorithm);
    }

    public MemorySegment plannerCreate(MemorySegment settings, Arena arena) {
        return this.context.outputHandle(plannerCreate, "planner", arena, settings);
    }

    public void plannerDestroy(MemorySegment handle) {
        voidCall(plannerDestroy, handle);
    }

    public MemorySegment plannerFindPath(
            MemorySegment planner, MemorySegment volume, MemorySegment query, Arena arena) {
        return NativeCallbackOwner.invoke(
                () -> this.context.outputHandle(plannerFindPath, "path", arena, planner, volume, query));
    }

    public void plannerGetAlgorithm(MemorySegment planner, MemorySegment output) {
        this.context.check(intCall(plannerGetAlgorithm, planner, output));
    }

    public void plannerCopyName(MemorySegment planner, MemorySegment output, long capacity, MemorySegment count) {
        this.context.check(intCall(plannerCopyName, planner, output, capacity, count));
    }

    public MemorySegment plannerRegistryCreate(Arena arena) {
        return this.context.outputHandle(plannerRegistryCreate, "planner registry", arena);
    }

    public void plannerRegistryDestroy(MemorySegment handle) {
        voidCall(plannerRegistryDestroy, handle);
    }

    public void plannerRegistryRegister(MemorySegment registry, MemorySegment planner, MemorySegment output) {
        this.context.check(intCall(plannerRegistryRegister, registry, planner, output));
    }

    public int plannerRegistryUnregister(MemorySegment registry, long id) {
        return intCall(plannerRegistryUnregister, registry, id);
    }

    public int plannerRegistryResolve(MemorySegment registry, long id, MemorySegment output) {
        return intCall(plannerRegistryResolve, registry, id, output);
    }

    public void plannerRegistryContains(MemorySegment registry, long id, MemorySegment output) {
        this.context.check(intCall(plannerRegistryContains, registry, id, output));
    }

    public void plannerRegistryGetCount(MemorySegment registry, MemorySegment output) {
        this.context.check(intCall(plannerRegistryGetCount, registry, output));
    }

    public MemorySegment pipelineCreate(MemorySegment planner, MemorySegment query, Arena arena) {
        return this.context.outputHandle(pipelineCreate, "compiled pipeline", arena, planner, query);
    }

    public void pipelineDestroy(MemorySegment handle) {
        voidCall(pipelineDestroy, handle);
    }

    public MemorySegment pipelineFindPath(
            MemorySegment pipeline, MemorySegment volume, MemorySegment start, MemorySegment goal, Arena arena) {
        return NativeCallbackOwner.invoke(() ->
                this.context.outputHandle(pipelineFindPath, "pipeline path", arena, pipeline, volume, start, goal));
    }

    public MemorySegment plannerRegistryCreateWithEvents(MemorySegment events, Arena arena) {
        return this.context.outputHandle(plannerRegistryCreateWithEvents, "planner registry", arena, events);
    }

    public void plannerRegistryClear(MemorySegment registry) {
        this.context.check(intCall(plannerRegistryClear, registry));
    }
}
