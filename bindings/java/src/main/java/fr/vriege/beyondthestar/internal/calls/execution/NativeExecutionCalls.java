package fr.vriege.beyondthestar.internal.calls.execution;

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

/** Typed execution ABI adapter; execution remains native. */
public final class NativeExecutionCalls {
    private final NativeCallContext context;
    private final MethodHandle cancellationCreate;
    private final MethodHandle cancellationCancel;
    private final MethodHandle cancellationDestroy;
    private final MethodHandle retainedBudgetCreate;
    private final MethodHandle retainedBudgetDestroy;
    private final MethodHandle retainedBudgetInfo;

    public NativeExecutionCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        cancellationCreate = bind(linker, dispatch, NativeAbi.Api.CANCELLATION_CREATE, ofInt(ADDRESS));
        cancellationCancel = bind(linker, dispatch, NativeAbi.Api.CANCELLATION_CANCEL, ofInt(ADDRESS));
        cancellationDestroy = bind(linker, dispatch, NativeAbi.Api.CANCELLATION_DESTROY, ofVoid(ADDRESS));
        retainedBudgetCreate = bind(linker, dispatch, NativeAbi.Api.RETAINED_BUDGET_CREATE, ofInt(JAVA_LONG, ADDRESS));
        retainedBudgetDestroy = bind(linker, dispatch, NativeAbi.Api.RETAINED_BUDGET_DESTROY, ofVoid(ADDRESS));
        retainedBudgetInfo = bind(linker, dispatch, NativeAbi.Api.RETAINED_BUDGET_INFO, ofInt(ADDRESS, ADDRESS));
    }

    public void cancellationCreate(MemorySegment output) {
        this.context.check(intCall(cancellationCreate, output));
    }

    public void cancellationCancel(MemorySegment value) {
        this.context.check(intCall(cancellationCancel, value));
    }

    public void cancellationDestroy(MemorySegment value) {
        voidCall(cancellationDestroy, value);
    }

    public MemorySegment retainedBudgetCreate(long maximumBytes, Arena arena) {
        return this.context.outputHandle(retainedBudgetCreate, "retained_budget_create", arena, maximumBytes);
    }

    public void retainedBudgetDestroy(MemorySegment value) {
        voidCall(retainedBudgetDestroy, value);
    }

    public void retainedBudgetInfo(MemorySegment value, MemorySegment output) {
        this.context.check(intCall(retainedBudgetInfo, value, output));
    }
}
