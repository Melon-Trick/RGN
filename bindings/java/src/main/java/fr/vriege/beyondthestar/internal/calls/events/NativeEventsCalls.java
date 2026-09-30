package fr.vriege.beyondthestar.internal.calls.events;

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

/** Typed events ABI adapter; execution remains native. */
public final class NativeEventsCalls {
    private final NativeCallContext context;
    private final MethodHandle eventsCreate;
    private final MethodHandle eventsDestroy;
    private final MethodHandle eventsDrain;
    private final MethodHandle eventsGetStats;

    public NativeEventsCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        eventsCreate = bind(linker, dispatch, NativeAbi.Api.EVENTS_CREATE, ofInt(JAVA_LONG, ADDRESS));
        eventsDestroy = bind(linker, dispatch, NativeAbi.Api.EVENTS_DESTROY, ofVoid(ADDRESS));
        eventsDrain = bind(linker, dispatch, NativeAbi.Api.EVENTS_DRAIN, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        eventsGetStats = bind(linker, dispatch, NativeAbi.Api.EVENTS_GET_STATS, ofInt(ADDRESS, ADDRESS));
    }

    public MemorySegment eventsCreate(long capacity, Arena arena) {
        return this.context.outputHandle(eventsCreate, "events", arena, capacity);
    }

    public void eventsDestroy(MemorySegment stream) {
        voidCall(eventsDestroy, stream);
    }

    public void eventsDrain(MemorySegment stream, MemorySegment data, long capacity, MemorySegment count) {
        this.context.check(intCall(eventsDrain, stream, data, capacity, count));
    }

    public void eventsGetStats(MemorySegment stream, MemorySegment stats) {
        this.context.check(intCall(eventsGetStats, stream, stats));
    }
}
