package fr.vriege.beyondthestar.internal.calls.engine.playback;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed enginePlayback ABI adapter; execution remains native. */
public final class NativeEnginePlaybackCalls {
    private final NativeCallContext context;
    private final MethodHandle engineCapturePlayback;
    private final MethodHandle engineTrafficPlayback;
    private final MethodHandle engineFormationPlayback;
    private final MethodHandle engineReplanPlayback;
    private final MethodHandle engineRecoverPlayback;

    public NativeEnginePlaybackCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        engineCapturePlayback =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_CAPTURE_PLAYBACK, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineTrafficPlayback = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_TRAFFIC_PLAYBACK,
                ofInt(
                        ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS,
                        ADDRESS));
        engineFormationPlayback = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_FORMATION_PLAYBACK,
                ofInt(
                        ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, JAVA_LONG,
                        ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        engineReplanPlayback = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_REPLAN_PLAYBACK,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        engineRecoverPlayback = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_RECOVER_PLAYBACK,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
    }

    public MemorySegment engineCapturePlayback(MemorySegment engine, MemorySegment agent, Arena arena) {
        return NativeCallbackOwner.invoke(
                () -> this.context.outputHandle(engineCapturePlayback, "navigation playback", arena, engine, agent));
    }

    public void engineTrafficPlayback(
            MemorySegment engine,
            MemorySegment table,
            MemorySegment observations,
            long count,
            MemorySegment predictors,
            MemorySegment contexts,
            MemorySegment traffic,
            MemorySegment recovery,
            MemorySegment current,
            MemorySegment candidate,
            MemorySegment info) {
        this.context.check(intCall(
                engineTrafficPlayback,
                engine,
                table,
                observations,
                count,
                predictors,
                contexts,
                traffic,
                recovery,
                current,
                candidate,
                info));
    }

    public void engineFormationPlayback(
            MemorySegment engine,
            MemorySegment table,
            MemorySegment observations,
            long count,
            MemorySegment predictors,
            MemorySegment contexts,
            MemorySegment frame,
            MemorySegment formation,
            MemorySegment slots,
            long slotCount,
            MemorySegment recovery,
            MemorySegment placement,
            MemorySegment assignments,
            long assignmentCapacity,
            MemorySegment output) {
        this.context.check(intCall(
                engineFormationPlayback,
                engine,
                table,
                observations,
                count,
                predictors,
                contexts,
                frame,
                formation,
                slots,
                slotCount,
                recovery,
                placement,
                assignments,
                assignmentCapacity,
                output));
    }

    public void engineReplanPlayback(
            MemorySegment engine,
            MemorySegment table,
            MemorySegment observations,
            long count,
            MemorySegment predictors,
            MemorySegment contexts,
            MemorySegment goals,
            MemorySegment settings,
            MemorySegment output) {
        this.context.check(intCall(
                engineReplanPlayback,
                engine,
                table,
                observations,
                count,
                predictors,
                contexts,
                goals,
                settings,
                output));
    }

    public void engineRecoverPlayback(
            MemorySegment engine,
            MemorySegment table,
            MemorySegment observations,
            long count,
            MemorySegment predictors,
            MemorySegment contexts,
            MemorySegment settings,
            MemorySegment output) {
        this.context.check(intCall(
                engineRecoverPlayback, engine, table, observations, count, predictors, contexts, settings, output));
    }
}
