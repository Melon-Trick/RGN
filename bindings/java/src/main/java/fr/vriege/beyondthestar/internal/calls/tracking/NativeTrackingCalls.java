package fr.vriege.beyondthestar.internal.calls.tracking;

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

/** Typed tracking ABI adapter; execution remains native. */
public final class NativeTrackingCalls {
    private final NativeCallContext context;
    private final MethodHandle trackerCreate;
    private final MethodHandle trackerDestroy;
    private final MethodHandle trackerUpdate;
    private final MethodHandle trackerInfo;
    private final MethodHandle trackerReset;

    public NativeTrackingCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        trackerCreate = bind(linker, dispatch, NativeAbi.Api.TRACKER_CREATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        trackerDestroy = bind(linker, dispatch, NativeAbi.Api.TRACKER_DESTROY, ofVoid(ADDRESS));
        trackerUpdate = bind(
                linker, dispatch, NativeAbi.Api.TRACKER_UPDATE, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        trackerInfo = bind(linker, dispatch, NativeAbi.Api.TRACKER_INFO, ofInt(ADDRESS, ADDRESS));
        trackerReset = bind(linker, dispatch, NativeAbi.Api.TRACKER_RESET, ofInt(ADDRESS));
    }

    public MemorySegment trackerCreate(MemorySegment source, MemorySegment settings, Arena arena) {
        return this.context.outputHandle(trackerCreate, "tracker_create", arena, source, settings);
    }

    public void trackerDestroy(MemorySegment tracker) {
        voidCall(trackerDestroy, tracker);
    }

    public void trackerUpdate(
            MemorySegment tracker,
            MemorySegment trajectory,
            MemorySegment agent,
            MemorySegment target,
            MemorySegment output) {
        this.context.check(intCall(trackerUpdate, tracker, trajectory, agent, target, output));
    }

    public void trackerInfo(MemorySegment tracker, MemorySegment output) {
        this.context.check(intCall(trackerInfo, tracker, output));
    }

    public void trackerReset(MemorySegment tracker) {
        this.context.check(intCall(trackerReset, tracker));
    }
}
