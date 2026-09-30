package fr.vriege.beyondthestar.internal.calls.observer;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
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

/** Typed observer ABI adapter; execution remains native. */
public final class NativeObserverCalls {
    private final NativeCallContext context;
    private final MethodHandle queryObserverCreate;
    private final MethodHandle queryObserverDestroy;

    public NativeObserverCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        queryObserverCreate = bind(linker, dispatch, NativeAbi.Api.QUERY_OBSERVER_CREATE, ofInt(ADDRESS, ADDRESS));
        queryObserverDestroy = bind(linker, dispatch, NativeAbi.Api.QUERY_OBSERVER_DESTROY, ofVoid(ADDRESS));
    }

    public MemorySegment queryObserverCreate(MemorySegment settings, Arena arena) {
        return this.context.outputHandle(queryObserverCreate, "query observer", arena, settings);
    }

    public void queryObserverDestroy(MemorySegment handle) {
        voidCall(queryObserverDestroy, handle);
    }
}
