package fr.vriege.rgn.internal.calls.movement;

import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.ofInt;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.ofVoid;
import static fr.vriege.rgn.internal.framework.invocation.NativeDowncalls.voidCall;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.internal.calls.runtime.NativeCallContext;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed movement ABI adapter; execution remains native. */
public final class NativeMovementCalls {
    private final NativeCallContext context;
    private final MethodHandle movementContinuationCapture;
    private final MethodHandle movementContinuationDestroy;
    private final MethodHandle movementContinuationInfo;
    private final MethodHandle movementContinuationStep;
    private final MethodHandle movementContinuationRevoke;

    private final MethodHandle movementSetTrajectoryCustom;
    private final MethodHandle movementSetTrajectoryConfigured;
    private final MethodHandle movementSetMotionPlan;
    private final MethodHandle movementSnapshot;
    private final MethodHandle movementCreate;
    private final MethodHandle movementDestroy;
    private final MethodHandle movementSetPath;
    private final MethodHandle movementSetTrajectory;
    private final MethodHandle movementUpdate;
    private final MethodHandle movementClear;
    private final MethodHandle movementSetBraking;
    private final MethodHandle movementGetBraking;
    private final MethodHandle movementGetProgress;
    private final MethodHandle movementPrepare;
    private final MethodHandle movementPreparationDestroy;
    private final MethodHandle movementPreparationInfo;
    private final MethodHandle movementPreparationPoints;
    private final MethodHandle movementPreparationController;

    public NativeMovementCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
        movementContinuationCapture = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOVEMENT_CONTINUATION_CAPTURE,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, JAVA_FLOAT, ADDRESS, ADDRESS));
        movementContinuationDestroy =
                bind(linker, dispatch, NativeAbi.Api.MOVEMENT_CONTINUATION_DESTROY, ofVoid(ADDRESS));
        movementContinuationInfo =
                bind(linker, dispatch, NativeAbi.Api.MOVEMENT_CONTINUATION_INFO, ofInt(ADDRESS, ADDRESS));
        movementContinuationStep = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOVEMENT_CONTINUATION_STEP,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS));
        movementContinuationRevoke =
                bind(linker, dispatch, NativeAbi.Api.MOVEMENT_CONTINUATION_REVOKE, ofVoid(ADDRESS));
        movementSetTrajectoryCustom = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOVEMENT_SET_TRAJECTORY_CUSTOM,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        movementSetTrajectoryConfigured = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOVEMENT_SET_TRAJECTORY_CONFIGURED,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        movementSetMotionPlan = bind(linker, dispatch, NativeAbi.Api.MOVEMENT_SET_MOTION_PLAN, ofInt(ADDRESS, ADDRESS));
        movementSnapshot = bind(linker, dispatch, NativeAbi.Api.MOVEMENT_SNAPSHOT, ofInt(ADDRESS, ADDRESS));
        movementCreate = bind(linker, dispatch, NativeAbi.Api.MOVEMENT_CREATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        movementDestroy = bind(linker, dispatch, NativeAbi.Api.MOVEMENT_DESTROY, ofVoid(ADDRESS));
        movementSetPath = bind(linker, dispatch, NativeAbi.Api.MOVEMENT_SET_PATH, ofInt(ADDRESS, ADDRESS));
        movementSetTrajectory = bind(
                linker, dispatch, NativeAbi.Api.MOVEMENT_SET_TRAJECTORY, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        movementUpdate =
                bind(linker, dispatch, NativeAbi.Api.MOVEMENT_UPDATE, ofInt(ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        movementClear = bind(linker, dispatch, NativeAbi.Api.MOVEMENT_CLEAR, ofVoid(ADDRESS));
        movementSetBraking = bind(linker, dispatch, NativeAbi.Api.MOVEMENT_SET_BRAKING, ofInt(ADDRESS, JAVA_INT));
        movementGetBraking = bind(linker, dispatch, NativeAbi.Api.MOVEMENT_GET_BRAKING, ofInt(ADDRESS, ADDRESS));
        movementGetProgress = bind(linker, dispatch, NativeAbi.Api.MOVEMENT_GET_PROGRESS, ofInt(ADDRESS, ADDRESS));
        movementPrepare =
                bind(linker, dispatch, NativeAbi.Api.MOVEMENT_PREPARE, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        movementPreparationDestroy =
                bind(linker, dispatch, NativeAbi.Api.MOVEMENT_PREPARATION_DESTROY, ofVoid(ADDRESS));
        movementPreparationInfo =
                bind(linker, dispatch, NativeAbi.Api.MOVEMENT_PREPARATION_INFO, ofInt(ADDRESS, ADDRESS));
        movementPreparationPoints = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOVEMENT_PREPARATION_POINTS,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        movementPreparationController =
                bind(linker, dispatch, NativeAbi.Api.MOVEMENT_PREPARATION_CONTROLLER, ofInt(ADDRESS, ADDRESS));
    }

    public MemorySegment movementContinuationCapture(
            MemorySegment table,
            long revision,
            MemorySegment members,
            long count,
            float step,
            MemorySegment controls,
            Arena arena) {
        return context.outputHandle(
                movementContinuationCapture,
                "movement continuation",
                arena,
                table,
                revision,
                members,
                count,
                step,
                controls);
    }

    public void movementContinuationDestroy(MemorySegment owner) {
        voidCall(movementContinuationDestroy, owner);
    }

    public void movementContinuationRevoke(MemorySegment owner) {
        voidCall(movementContinuationRevoke, owner);
    }

    public void movementContinuationInfo(MemorySegment owner, MemorySegment info) {
        context.check(intCall(movementContinuationInfo, owner, info));
    }

    public void movementContinuationStep(
            MemorySegment owner,
            MemorySegment observations,
            long count,
            MemorySegment output,
            long capacity,
            MemorySegment info) {
        context.check(intCall(movementContinuationStep, owner, observations, count, output, capacity, info));
    }

    public MemorySegment movementPrepare(
            MemorySegment source, MemorySegment state, MemorySegment settings, Arena arena) {
        return context.outputHandle(movementPrepare, "movement preparation", arena, source, state, settings);
    }

    public MemorySegment movementPreparationController(MemorySegment owner, Arena arena) {
        return context.outputHandle(movementPreparationController, "prepared controller", arena, owner);
    }

    public void movementPreparationDestroy(MemorySegment owner) {
        voidCall(movementPreparationDestroy, owner);
    }

    public void movementPreparationInfo(MemorySegment owner, MemorySegment info) {
        context.check(intCall(movementPreparationInfo, owner, info));
    }

    public void movementPreparationPoints(
            MemorySegment owner, MemorySegment points, long capacity, MemorySegment count) {
        context.check(intCall(movementPreparationPoints, owner, points, capacity, count));
    }

    public void movementSetMotionPlan(MemorySegment controller, MemorySegment plan) {
        this.context.check(intCall(movementSetMotionPlan, controller, plan));
    }

    public MemorySegment movementSnapshot(MemorySegment controller, Arena arena) {
        return this.context.outputHandle(movementSnapshot, "controller snapshot", arena, controller);
    }

    public boolean movementGetBraking(MemorySegment controller) {
        try (var arena = Arena.ofConfined()) {
            var result = arena.allocate(JAVA_INT);
            this.context.check(intCall(movementGetBraking, controller, result));
            return result.get(JAVA_INT, 0) != 0;
        }
    }

    public void movementSetBraking(MemorySegment controller, boolean braking) {
        this.context.check(intCall(movementSetBraking, controller, braking ? 1 : 0));
    }

    public void movementSetTrajectory(
            MemorySegment controller,
            MemorySegment path,
            MemorySegment volume,
            MemorySegment config,
            MemorySegment smoothing) {
        this.context.check(intCall(movementSetTrajectoryConfigured, controller, path, volume, config, smoothing));
    }

    public MemorySegment movementCreate(MemorySegment agent, MemorySegment config, Arena arena) {
        return this.context.outputHandle(movementCreate, "movement controller", arena, agent, config);
    }

    public void movementDestroy(MemorySegment handle) {
        voidCall(movementDestroy, handle);
    }

    public void movementSetPath(MemorySegment controller, MemorySegment path) {
        this.context.check(intCall(movementSetPath, controller, path));
    }

    public void movementSetTrajectory(
            MemorySegment controller, MemorySegment path, MemorySegment volume, MemorySegment config) {
        this.context.check(intCall(movementSetTrajectory, controller, path, volume, config));
    }

    public void movementUpdate(MemorySegment controller, MemorySegment state, float deltaTime, MemorySegment output) {
        this.context.check(intCall(movementUpdate, controller, state, deltaTime, output));
    }

    public void movementClear(MemorySegment controller) {
        voidCall(movementClear, controller);
    }

    public void movementProgress(MemorySegment controller, MemorySegment output) {
        this.context.check(intCall(movementGetProgress, controller, output));
    }

    public void movementSetTrajectoryCustom(
            MemorySegment controller,
            MemorySegment path,
            MemorySegment volume,
            MemorySegment fitting,
            MemorySegment smoothing,
            MemorySegment strategy) {
        this.context.check(
                intCall(movementSetTrajectoryCustom, controller, path, volume, fitting, smoothing, strategy));
    }
}
