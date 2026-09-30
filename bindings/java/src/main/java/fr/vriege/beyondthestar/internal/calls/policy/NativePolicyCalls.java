package fr.vriege.beyondthestar.internal.calls.policy;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed policy ABI adapter; execution remains native. */
public final class NativePolicyCalls {
    private final NativeCallContext context;
    private final MethodHandle queryPolicyRetain;
    private final MethodHandle queryPolicyEvaluate;
    private final MethodHandle queryPolicyCreate;
    private final MethodHandle queryPolicyDestroy;

    public NativePolicyCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        queryPolicyRetain = bind(linker, dispatch, NativeAbi.Api.QUERY_POLICY_RETAIN, ofInt(ADDRESS, ADDRESS));
        queryPolicyEvaluate =
                bind(linker, dispatch, NativeAbi.Api.QUERY_POLICY_EVALUATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        queryPolicyCreate = bind(linker, dispatch, NativeAbi.Api.QUERY_POLICY_CREATE, ofInt(ADDRESS, ADDRESS));
        queryPolicyDestroy = bind(linker, dispatch, NativeAbi.Api.QUERY_POLICY_DESTROY, ofVoid(ADDRESS));
    }

    public MemorySegment queryPolicyRetain(MemorySegment value, Arena arena) {
        return this.context.outputHandle(queryPolicyRetain, "query_policy_retain", arena, value);
    }

    public void queryPolicyEvaluate(MemorySegment value, MemorySegment context, MemorySegment output) {
        this.context.check(intCall(queryPolicyEvaluate, value, context, output));
    }

    public MemorySegment queryPolicyCreate(MemorySegment settings, Arena arena) {
        return this.context.outputHandle(queryPolicyCreate, "query policy", arena, settings);
    }

    public void queryPolicyDestroy(MemorySegment policy) {
        voidCall(queryPolicyDestroy, policy);
    }
}
