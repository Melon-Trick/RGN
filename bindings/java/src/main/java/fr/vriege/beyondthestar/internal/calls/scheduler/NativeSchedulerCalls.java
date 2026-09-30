package fr.vriege.beyondthestar.internal.calls.scheduler;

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

/** Typed scheduler ABI adapter; execution remains native. */
public final class NativeSchedulerCalls {
    private final NativeCallContext context;
    private final MethodHandle schedulerCreate;
    private final MethodHandle schedulerDestroy;
    private final MethodHandle schedulerGetStats;
    private final MethodHandle schedulerSubmit;
    private final MethodHandle queryDestroy;
    private final MethodHandle queryId;
    private final MethodHandle queryState;
    private final MethodHandle queryCancel;
    private final MethodHandle queryWait;
    private final MethodHandle queryGetResult;

    public NativeSchedulerCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        schedulerCreate = bind(linker, dispatch, NativeAbi.Api.SCHEDULER_CREATE, ofInt(ADDRESS, ADDRESS));
        schedulerDestroy = bind(linker, dispatch, NativeAbi.Api.SCHEDULER_DESTROY, ofVoid(ADDRESS));
        schedulerGetStats = bind(linker, dispatch, NativeAbi.Api.SCHEDULER_GET_STATS, ofInt(ADDRESS, ADDRESS));
        schedulerSubmit =
                bind(linker, dispatch, NativeAbi.Api.SCHEDULER_SUBMIT, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        queryDestroy = bind(linker, dispatch, NativeAbi.Api.QUERY_DESTROY, ofVoid(ADDRESS));
        queryId = bind(linker, dispatch, NativeAbi.Api.QUERY_ID, ofLong(ADDRESS));
        queryState = bind(linker, dispatch, NativeAbi.Api.QUERY_STATE, ofInt(ADDRESS));
        queryCancel = bind(linker, dispatch, NativeAbi.Api.QUERY_CANCEL, ofInt(ADDRESS));
        queryWait = bind(linker, dispatch, NativeAbi.Api.QUERY_WAIT, ofInt(ADDRESS, JAVA_LONG));
        queryGetResult = bind(linker, dispatch, NativeAbi.Api.QUERY_GET_RESULT, ofInt(ADDRESS, ADDRESS));
    }

    public MemorySegment schedulerCreate(MemorySegment config, Arena arena) {
        return this.context.outputHandle(schedulerCreate, "scheduler", arena, config);
    }

    public void schedulerDestroy(MemorySegment handle) {
        voidCall(schedulerDestroy, handle);
    }

    public void schedulerStats(MemorySegment scheduler, MemorySegment output) {
        this.context.check(intCall(schedulerGetStats, scheduler, output));
    }

    public MemorySegment schedulerSubmit(
            MemorySegment scheduler, MemorySegment snapshot, MemorySegment query, Arena arena) {
        return this.context.outputHandle(schedulerSubmit, "query", arena, scheduler, snapshot, query);
    }

    public void queryDestroy(MemorySegment handle) {
        voidCall(queryDestroy, handle);
    }

    public long queryId(MemorySegment query) {
        return longCall(queryId, query);
    }

    public int queryState(MemorySegment query) {
        return intCall(queryState, query);
    }

    public int queryCancel(MemorySegment query) {
        return intCall(queryCancel, query);
    }

    public int queryWait(MemorySegment query, long timeoutMilliseconds) {
        return intCall(queryWait, query, timeoutMilliseconds);
    }

    public MemorySegment queryResult(MemorySegment query, Arena arena) {
        return this.context.outputHandle(queryGetResult, "path", arena, query);
    }
}
