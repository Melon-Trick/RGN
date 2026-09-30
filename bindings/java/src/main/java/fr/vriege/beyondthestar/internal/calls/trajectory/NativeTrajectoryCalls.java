package fr.vriege.beyondthestar.internal.calls.trajectory;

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
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed trajectory ABI adapter; execution remains native. */
public final class NativeTrajectoryCalls {
    private final NativeCallContext context;
    private final MethodHandle trajectorySampleSpan;
    private final MethodHandle smoothingStrategyCreate;
    private final MethodHandle smoothingStrategyDestroy;
    private final MethodHandle trajectoryCreateCustom;
    private final MethodHandle trajectoryCreate;
    private final MethodHandle trajectoryCreateConfigured;
    private final MethodHandle trajectoryDestroy;
    private final MethodHandle trajectoryGetInfo;
    private final MethodHandle trajectorySample;
    private final MethodHandle motionPlanDestroy;
    private final MethodHandle motionPlanGetInfo;
    private final MethodHandle motionPlanSample;
    private final MethodHandle motionPlanGetPath;
    private final MethodHandle motionPlanGetDiagnostics;
    private final MethodHandle motionPlanGetSegmentCount;
    private final MethodHandle motionPlanGetSegment;
    private final MethodHandle motionPlanGetDeparture;
    private final MethodHandle motionPlanGetDepartureGuidePoint;

    public NativeTrajectoryCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        trajectorySampleSpan = bind(
                linker, dispatch, NativeAbi.Api.TRAJECTORY_SAMPLE_SPAN, ofInt(ADDRESS, JAVA_LONG, JAVA_FLOAT, ADDRESS));
        smoothingStrategyCreate =
                bind(linker, dispatch, NativeAbi.Api.SMOOTHING_STRATEGY_CREATE, ofInt(ADDRESS, ADDRESS));
        smoothingStrategyDestroy = bind(linker, dispatch, NativeAbi.Api.SMOOTHING_STRATEGY_DESTROY, ofVoid(ADDRESS));
        trajectoryCreateCustom = bind(
                linker,
                dispatch,
                NativeAbi.Api.TRAJECTORY_CREATE_CUSTOM,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        trajectoryCreate =
                bind(linker, dispatch, NativeAbi.Api.TRAJECTORY_CREATE, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        trajectoryCreateConfigured = bind(
                linker,
                dispatch,
                NativeAbi.Api.TRAJECTORY_CREATE_CONFIGURED,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        trajectoryDestroy = bind(linker, dispatch, NativeAbi.Api.TRAJECTORY_DESTROY, ofVoid(ADDRESS));
        trajectoryGetInfo = bind(linker, dispatch, NativeAbi.Api.TRAJECTORY_GET_INFO, ofInt(ADDRESS, ADDRESS));
        trajectorySample = bind(linker, dispatch, NativeAbi.Api.TRAJECTORY_SAMPLE, ofInt(ADDRESS, JAVA_FLOAT, ADDRESS));
        motionPlanDestroy = bind(linker, dispatch, NativeAbi.Api.MOTION_PLAN_DESTROY, ofVoid(ADDRESS));
        motionPlanGetInfo =
                bind(linker, dispatch, NativeAbi.Api.MOTION_PLAN_GET_INFO, ofInt(ADDRESS, ADDRESS, ADDRESS));
        motionPlanSample =
                bind(linker, dispatch, NativeAbi.Api.MOTION_PLAN_SAMPLE, ofInt(ADDRESS, JAVA_FLOAT, ADDRESS));
        motionPlanGetPath = bind(linker, dispatch, NativeAbi.Api.MOTION_PLAN_GET_PATH, ofInt(ADDRESS, ADDRESS));
        motionPlanGetDiagnostics =
                bind(linker, dispatch, NativeAbi.Api.MOTION_PLAN_GET_DIAGNOSTICS, ofInt(ADDRESS, ADDRESS));
        motionPlanGetSegmentCount =
                bind(linker, dispatch, NativeAbi.Api.MOTION_PLAN_GET_SEGMENT_COUNT, ofInt(ADDRESS, ADDRESS));
        motionPlanGetSegment = bind(
                linker, dispatch, NativeAbi.Api.MOTION_PLAN_GET_SEGMENT, ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        motionPlanGetDeparture =
                bind(linker, dispatch, NativeAbi.Api.MOTION_PLAN_GET_DEPARTURE, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        motionPlanGetDepartureGuidePoint = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOTION_PLAN_GET_DEPARTURE_GUIDE_POINT,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
    }

    public void trajectorySampleSpan(MemorySegment trajectory, long span, float parameter, MemorySegment output) {
        this.context.check(intCall(trajectorySampleSpan, trajectory, span, parameter, output));
    }

    public MemorySegment trajectoryCreate(
            MemorySegment path, MemorySegment volume, MemorySegment config, MemorySegment smoothing, Arena arena) {
        return this.context.outputHandle(
                trajectoryCreateConfigured, "trajectory", arena, path, volume, config, smoothing);
    }

    public MemorySegment trajectoryCreate(MemorySegment path, MemorySegment volume, MemorySegment config, Arena arena) {
        return this.context.outputHandle(trajectoryCreate, "trajectory", arena, path, volume, config);
    }

    public void trajectoryDestroy(MemorySegment handle) {
        voidCall(trajectoryDestroy, handle);
    }

    public void trajectoryInfo(MemorySegment trajectory, MemorySegment output) {
        this.context.check(intCall(trajectoryGetInfo, trajectory, output));
    }

    public void trajectorySample(MemorySegment trajectory, float distance, MemorySegment output) {
        this.context.check(intCall(trajectorySample, trajectory, distance, output));
    }

    public MemorySegment smoothingStrategyCreate(MemorySegment settings, Arena arena) {
        return this.context.outputHandle(smoothingStrategyCreate, "smoothing strategy", arena, settings);
    }

    public void smoothingStrategyDestroy(MemorySegment strategy) {
        voidCall(smoothingStrategyDestroy, strategy);
    }

    public MemorySegment trajectoryCreateCustom(
            MemorySegment path,
            MemorySegment volume,
            MemorySegment fitting,
            MemorySegment smoothing,
            MemorySegment strategy,
            Arena arena) {
        return this.context.outputHandle(
                trajectoryCreateCustom, "custom trajectory", arena, path, volume, fitting, smoothing, strategy);
    }

    public void motionPlanDestroy(MemorySegment plan) {
        voidCall(motionPlanDestroy, plan);
    }

    public void motionPlanInfo(MemorySegment plan, MemorySegment status, MemorySegment curve) {
        this.context.check(intCall(motionPlanGetInfo, plan, status, curve));
    }

    public void motionPlanDiagnostics(MemorySegment plan, MemorySegment output) {
        this.context.check(intCall(motionPlanGetDiagnostics, plan, output));
    }

    public long motionPlanSegmentCount(MemorySegment plan, Arena arena) {
        return this.context.readCount(motionPlanGetSegmentCount, plan, arena);
    }

    public MemorySegment motionPlanSegment(MemorySegment plan, long index, MemorySegment info, Arena arena) {
        return this.context.outputHandle(motionPlanGetSegment, "motion segment", arena, plan, index, info);
    }

    public boolean motionPlanDeparture(MemorySegment plan, long index, MemorySegment output) {
        int status = intCall(motionPlanGetDeparture, plan, index, output);
        if (status == NativeStatus.NOT_READY.nativeValue()) {
            return false;
        }
        this.context.check(status);
        return true;
    }

    public void motionPlanDepartureGuidePoint(MemorySegment plan, long segment, long point, MemorySegment output) {
        this.context.check(intCall(motionPlanGetDepartureGuidePoint, plan, segment, point, output));
    }

    public void motionPlanSample(MemorySegment plan, float distance, MemorySegment output) {
        this.context.check(intCall(motionPlanSample, plan, distance, output));
    }

    public MemorySegment motionPlanPath(MemorySegment plan, Arena arena) {
        return this.context.outputHandle(motionPlanGetPath, "motion plan source path", arena, plan);
    }
}
