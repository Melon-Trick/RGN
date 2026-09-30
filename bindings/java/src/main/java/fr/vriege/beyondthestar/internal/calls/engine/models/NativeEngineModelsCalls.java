package fr.vriege.beyondthestar.internal.calls.engine.models;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed engineModels ABI adapter; execution remains native. */
public final class NativeEngineModelsCalls {
    private final NativeCallContext context;
    private final MethodHandle engineDrivenStep;
    private final MethodHandle engineDrivenSchedule;

    public NativeEngineModelsCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        engineDrivenStep = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_DRIVEN_STEP,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS, ADDRESS));
        engineDrivenSchedule = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_DRIVEN_SCHEDULE,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
    }

    public void engineDrivenStep(
            MemorySegment engine,
            MemorySegment agent,
            MemorySegment input,
            float dt,
            MemorySegment frame,
            MemorySegment movement) {
        NativeCallbackOwner.invoke(() -> {
            this.context.check(intCall(engineDrivenStep, engine, agent, input, dt, frame, movement));
            return null;
        });
    }

    public void engineDrivenSchedule(
            MemorySegment engine,
            MemorySegment agent,
            MemorySegment input,
            MemorySegment settings,
            MemorySegment points,
            long capacity,
            MemorySegment output) {
        NativeCallbackOwner.invoke(() -> {
            this.context.check(intCall(engineDrivenSchedule, engine, agent, input, settings, points, capacity, output));
            return null;
        });
    }
}
