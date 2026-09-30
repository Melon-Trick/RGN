package fr.vriege.beyondthestar.internal.calls.engine.actions;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed engineActions ABI adapter; execution remains native. */
public final class NativeEngineActionsCalls {
    private final NativeCallContext context;
    private final MethodHandle engineUpdateAction;
    private final MethodHandle engineRegisterExternalAction;
    private final MethodHandle engineUnregisterExternalAction;
    private final MethodHandle engineCapturePendingAction;
    private final MethodHandle engineCompleteAction;

    public NativeEngineActionsCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        engineUpdateAction = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_UPDATE_ACTION,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        engineRegisterExternalAction = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_REGISTER_EXTERNAL_ACTION,
                ofInt(ADDRESS, JAVA_INT, JAVA_LONG, ADDRESS));
        engineUnregisterExternalAction = bind(
                linker, dispatch, NativeAbi.Api.ENGINE_UNREGISTER_EXTERNAL_ACTION, ofInt(ADDRESS, JAVA_INT, JAVA_LONG));
        engineCapturePendingAction =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_CAPTURE_PENDING_ACTION, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineCompleteAction = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_COMPLETE_ACTION,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_INT));
    }

    public void engineUpdateAction(
            MemorySegment engine,
            MemorySegment agent,
            long execution,
            long request,
            MemorySegment observed,
            MemorySegment proposed,
            float dt,
            MemorySegment output) {
        this.context.check(
                intCall(engineUpdateAction, engine, agent, execution, request, observed, proposed, dt, output));
    }

    public void engineRegisterExternalAction(MemorySegment engine, int target, long identity, MemorySegment policy) {
        this.context.check(intCall(engineRegisterExternalAction, engine, target, identity, policy));
    }

    public void engineUnregisterExternalAction(MemorySegment engine, int target, long identity) {
        this.context.check(intCall(engineUnregisterExternalAction, engine, target, identity));
    }

    public MemorySegment engineCapturePendingAction(MemorySegment engine, MemorySegment agent, Arena arena) {
        MemorySegment output = arena.allocate(ADDRESS);
        int status = intCall(engineCapturePendingAction, engine, agent, output);
        if (status == NativeStatus.NOT_READY.nativeValue()) return MemorySegment.NULL;
        this.context.check(status);
        return output.get(ADDRESS, 0);
    }

    public void engineCompleteAction(
            MemorySegment engine, MemorySegment agent, long execution, long request, int outcome) {
        this.context.check(intCall(engineCompleteAction, engine, agent, execution, request, outcome));
    }
}
