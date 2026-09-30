package fr.vriege.beyondthestar.internal.calls.playback;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed playback ABI adapter; execution remains native. */
public final class NativePlaybackCalls {
    private final NativeCallContext context;
    private final MethodHandle playbackDestroy;
    private final MethodHandle playbackUpdate;
    private final MethodHandle playbackStatus;
    private final MethodHandle playbackCaptureAction;
    private final MethodHandle playbackCompleteAction;
    private final MethodHandle playbackMotionPlan;
    private final MethodHandle playbackSchedule;

    public NativePlaybackCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        playbackDestroy = bind(linker, dispatch, NativeAbi.Api.PLAYBACK_DESTROY, ofVoid(ADDRESS));
        playbackUpdate =
                bind(linker, dispatch, NativeAbi.Api.PLAYBACK_UPDATE, ofInt(ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        playbackStatus = bind(linker, dispatch, NativeAbi.Api.PLAYBACK_STATUS, ofInt(ADDRESS, ADDRESS));
        playbackCaptureAction = bind(linker, dispatch, NativeAbi.Api.PLAYBACK_CAPTURE_ACTION, ofInt(ADDRESS, ADDRESS));
        playbackCompleteAction = bind(
                linker,
                dispatch,
                NativeAbi.Api.PLAYBACK_COMPLETE_ACTION,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_INT));
        playbackMotionPlan = bind(linker, dispatch, NativeAbi.Api.PLAYBACK_MOTION_PLAN, ofInt(ADDRESS, ADDRESS));
        playbackSchedule = bind(
                linker,
                dispatch,
                NativeAbi.Api.PLAYBACK_SCHEDULE,
                ofInt(
                        ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS,
                        ADDRESS));
    }

    public void playbackSchedule(
            MemorySegment playback,
            MemorySegment initial,
            MemorySegment settings,
            MemorySegment predictor,
            MemorySegment userData,
            MemorySegment points,
            long capacity,
            MemorySegment count,
            MemorySegment terminal,
            MemorySegment steps,
            MemorySegment status) {
        this.context.check(intCall(
                playbackSchedule,
                playback,
                initial,
                settings,
                predictor,
                userData,
                points,
                capacity,
                count,
                terminal,
                steps,
                status));
    }

    public void playbackDestroy(MemorySegment playback) {
        voidCall(playbackDestroy, playback);
    }

    public void playbackUpdate(MemorySegment playback, MemorySegment state, float dt, MemorySegment frame) {
        NativeCallbackOwner.invoke(() -> {
            this.context.check(intCall(playbackUpdate, playback, state, dt, frame));
            return null;
        });
    }

    public void playbackStatus(MemorySegment playback, MemorySegment frame) {
        this.context.check(intCall(playbackStatus, playback, frame));
    }

    public MemorySegment playbackCaptureAction(MemorySegment playback, Arena arena) {
        MemorySegment output = arena.allocate(ADDRESS);
        int status = intCall(playbackCaptureAction, playback, output);
        if (status == NativeStatus.NOT_READY.nativeValue()) return MemorySegment.NULL;
        this.context.check(status);
        return output.get(ADDRESS, 0);
    }

    public void playbackCompleteAction(MemorySegment playback, long execution, long request, int outcome) {
        this.context.check(intCall(playbackCompleteAction, playback, execution, request, outcome));
    }

    public MemorySegment playbackMotionPlan(MemorySegment playback, Arena arena) {
        return this.context.outputHandle(playbackMotionPlan, "playback motion plan", arena, playback);
    }
}
