package fr.vriege.beyondthestar.internal.calls.batch;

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

/** Typed batch ABI adapter; execution remains native. */
public final class NativeBatchCalls {
    private final NativeCallContext context;
    private final MethodHandle batchCreate;
    private final MethodHandle batchAdd;
    private final MethodHandle batchExecute;
    private final MethodHandle batchCancel;
    private final MethodHandle batchCount;
    private final MethodHandle batchResult;
    private final MethodHandle batchDestroy;

    public NativeBatchCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        batchCreate = bind(linker, dispatch, NativeAbi.Api.BATCH_CREATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        batchAdd = bind(linker, dispatch, NativeAbi.Api.BATCH_ADD, ofInt(ADDRESS, ADDRESS));
        batchExecute = bind(linker, dispatch, NativeAbi.Api.BATCH_EXECUTE, ofInt(ADDRESS));
        batchCancel = bind(linker, dispatch, NativeAbi.Api.BATCH_CANCEL, ofVoid(ADDRESS));
        batchCount = bind(linker, dispatch, NativeAbi.Api.BATCH_COUNT, ofInt(ADDRESS, ADDRESS));
        batchResult = bind(linker, dispatch, NativeAbi.Api.BATCH_RESULT, ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        batchDestroy = bind(linker, dispatch, NativeAbi.Api.BATCH_DESTROY, ofVoid(ADDRESS));
    }

    public MemorySegment batchCreate(MemorySegment provider, MemorySegment settings, Arena arena) {
        return this.context.outputHandle(batchCreate, "batch_create", arena, provider, settings);
    }

    public void batchAdd(MemorySegment value, MemorySegment query) {
        this.context.check(intCall(batchAdd, value, query));
    }

    public void batchExecute(MemorySegment value) {
        this.context.check(intCall(batchExecute, value));
    }

    public void batchCancel(MemorySegment value) {
        voidCall(batchCancel, value);
    }

    public void batchCount(MemorySegment value, MemorySegment out) {
        this.context.check(intCall(batchCount, value, out));
    }

    public void batchResult(MemorySegment value, long index, MemorySegment status, MemorySegment path) {
        this.context.check(intCall(batchResult, value, index, status, path));
    }

    public void batchDestroy(MemorySegment value) {
        voidCall(batchDestroy, value);
    }
}
