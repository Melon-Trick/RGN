package fr.vriege.beyondthestar.internal.calls.engine;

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

/** Typed engine ABI adapter; execution remains native. */
public final class NativeEngineCalls {
    private final NativeCallContext context;
    private final MethodHandle engineCreate;
    private final MethodHandle engineDestroy;
    private final MethodHandle engineGetRuntimeStats;

    public NativeEngineCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        engineCreate = bind(linker, dispatch, NativeAbi.Api.ENGINE_CREATE, ofInt(ADDRESS, ADDRESS));
        engineDestroy = bind(linker, dispatch, NativeAbi.Api.ENGINE_DESTROY, ofVoid(ADDRESS));
        engineGetRuntimeStats = bind(linker, dispatch, NativeAbi.Api.ENGINE_GET_RUNTIME_STATS, ofInt(ADDRESS, ADDRESS));
    }

    public MemorySegment engineCreate(MemorySegment config, Arena arena) {
        return this.context.outputHandle(engineCreate, "navigation engine", arena, config);
    }

    public void engineDestroy(MemorySegment engine) {
        voidCall(engineDestroy, engine);
    }

    public void engineRuntimeStats(MemorySegment engine, MemorySegment outputStats) {
        this.context.check(intCall(engineGetRuntimeStats, engine, outputStats));
    }
}
