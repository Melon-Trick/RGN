package fr.vriege.beyondthestar.internal.calls.actions;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed actions ABI adapter; execution remains native. */
public final class NativeActionsCalls {
    private final NativeCallContext context;
    private final MethodHandle actionTrajectoryCreate;
    private final MethodHandle actionTrajectoryDestroy;
    private final MethodHandle actionTrajectorySample;
    private final MethodHandle actionTrajectoryReservedStep;
    private final MethodHandle actionTrajectoryCustom;
    private final MethodHandle actionTrajectoryAdvance;
    private final MethodHandle actionTrajectorySchedule;
    private final MethodHandle actionDestroy;
    private final MethodHandle actionGetInfo;
    private final MethodHandle actionCopyGuidePoints;

    public NativeActionsCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        actionTrajectoryCreate = bind(
                linker,
                dispatch,
                NativeAbi.Api.ACTION_TRAJECTORY_CREATE,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        actionTrajectoryDestroy = bind(linker, dispatch, NativeAbi.Api.ACTION_TRAJECTORY_DESTROY, ofVoid(ADDRESS));
        actionTrajectorySample =
                bind(linker, dispatch, NativeAbi.Api.ACTION_TRAJECTORY_SAMPLE, ofInt(ADDRESS, JAVA_FLOAT, ADDRESS));
        actionTrajectoryReservedStep = bind(
                linker,
                dispatch,
                NativeAbi.Api.ACTION_TRAJECTORY_RESERVED_STEP,
                ofInt(
                        ADDRESS,
                        JAVA_FLOAT,
                        ADDRESS,
                        JAVA_LONG,
                        JAVA_LONG,
                        JAVA_FLOAT,
                        ADDRESS,
                        ADDRESS,
                        JAVA_FLOAT,
                        ADDRESS,
                        ADDRESS,
                        ADDRESS));
        actionTrajectoryCustom =
                bind(linker, dispatch, NativeAbi.Api.ACTION_TRAJECTORY_CUSTOM, ofInt(ADDRESS, ADDRESS));
        actionTrajectoryAdvance = bind(
                linker,
                dispatch,
                NativeAbi.Api.ACTION_TRAJECTORY_ADVANCE,
                ofInt(ADDRESS, JAVA_FLOAT, JAVA_FLOAT, ADDRESS, ADDRESS));
        actionTrajectorySchedule = bind(
                linker,
                dispatch,
                NativeAbi.Api.ACTION_TRAJECTORY_SCHEDULE,
                ofInt(ADDRESS, JAVA_FLOAT, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        actionDestroy = bind(linker, dispatch, NativeAbi.Api.ACTION_DESTROY, FunctionDescriptor.ofVoid(ADDRESS));
        actionGetInfo = bind(linker, dispatch, NativeAbi.Api.ACTION_GET_INFO, ofInt(ADDRESS, ADDRESS, ADDRESS));
        actionCopyGuidePoints = bind(
                linker,
                dispatch,
                NativeAbi.Api.ACTION_COPY_GUIDE_POINTS,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
    }

    public void actionTrajectoryReservedStep(
            MemorySegment curve,
            float elapsed,
            MemorySegment table,
            long revision,
            long identity,
            float radius,
            MemorySegment offset,
            MemorySegment observed,
            float dt,
            MemorySegment state,
            MemorySegment next,
            MemorySegment conflict) {
        NativeCallbackOwner.invoke(() -> {
            this.context.check(intCall(
                    actionTrajectoryReservedStep,
                    curve,
                    elapsed,
                    table,
                    revision,
                    identity,
                    radius,
                    offset,
                    observed,
                    dt,
                    state,
                    next,
                    conflict));
            return null;
        });
    }

    public void actionTrajectoryAdvance(
            MemorySegment curve, float elapsed, float dt, MemorySegment state, MemorySegment next) {
        NativeCallbackOwner.invoke(() -> {
            this.context.check(intCall(actionTrajectoryAdvance, curve, elapsed, dt, state, next));
            return null;
        });
    }

    public void actionTrajectorySchedule(
            MemorySegment curve,
            float elapsed,
            MemorySegment settings,
            MemorySegment points,
            long capacity,
            MemorySegment count,
            MemorySegment terminal,
            MemorySegment steps,
            MemorySegment status) {
        NativeCallbackOwner.invoke(() -> {
            this.context.check(intCall(
                    actionTrajectorySchedule,
                    curve,
                    elapsed,
                    settings,
                    points,
                    capacity,
                    count,
                    terminal,
                    steps,
                    status));
            return null;
        });
    }

    public void actionTrajectoryCustom(MemorySegment callbacks, MemorySegment output) {
        this.context.check(intCall(actionTrajectoryCustom, callbacks, output));
    }

    public void actionTrajectoryCreate(
            MemorySegment action,
            MemorySegment guide,
            long maximumGuidePoints,
            MemorySegment output,
            MemorySegment duration) {
        this.context.check(intCall(actionTrajectoryCreate, action, guide, maximumGuidePoints, output, duration));
    }

    public void actionTrajectoryDestroy(MemorySegment trajectory) {
        voidCall(actionTrajectoryDestroy, trajectory);
    }

    public void actionTrajectorySample(MemorySegment trajectory, float seconds, MemorySegment output) {
        NativeCallbackOwner.invoke(() -> {
            this.context.check(intCall(actionTrajectorySample, trajectory, seconds, output));
            return null;
        });
    }

    public void actionDestroy(MemorySegment action) {
        voidCall(actionDestroy, action);
    }

    public void actionInfo(MemorySegment action, MemorySegment info, MemorySegment traversal) {
        this.context.check(intCall(actionGetInfo, action, info, traversal));
    }

    public void actionCopyGuidePoints(MemorySegment action, long first, long count, MemorySegment output) {
        this.context.check(intCall(actionCopyGuidePoints, action, first, count, output));
    }
}
