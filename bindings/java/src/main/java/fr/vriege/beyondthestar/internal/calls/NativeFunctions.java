package fr.vriege.beyondthestar.internal.calls;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import fr.vriege.beyondthestar.runtime.NativeVersion;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.Linker;
import java.lang.foreign.MemoryLayout;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SymbolLookup;
import java.lang.invoke.MethodHandle;
import java.nio.file.Path;
import java.util.EnumSet;
import java.util.List;

/** Strongly typed downcalls for ABI 1.120. */
public final class NativeFunctions {
    private final MethodHandle avoidanceBeginIntentStep;
    private final MethodHandle avoidanceFinishIntentStep;

    public void avoidanceBeginIntentStep(
            MemorySegment system,
            MemorySegment sources,
            long count,
            MemorySegment settings,
            int thread,
            MemorySegment work,
            MemorySegment info) {
        check(intCall(avoidanceBeginIntentStep, system, sources, count, settings, thread, work, info));
    }

    public void avoidanceFinishIntentStep(
            MemorySegment system,
            MemorySegment work,
            MemorySegment sources,
            long count,
            MemorySegment settings,
            MemorySegment info) {
        check(intCall(avoidanceFinishIntentStep, system, work, sources, count, settings, info));
    }

    private final MethodHandle avoidanceCaptureIntents;

    public void avoidanceCaptureIntents(
            MemorySegment system,
            MemorySegment sources,
            long count,
            MemorySegment settings,
            int start,
            int thread,
            MemorySegment work,
            MemorySegment info) {
        check(intCall(avoidanceCaptureIntents, system, sources, count, settings, start, thread, work, info));
    }

    private final MethodHandle preparedAvoidanceIntentsExecute;

    public void preparedAvoidanceIntentsExecute(MemorySegment work) {
        check(intCall(preparedAvoidanceIntentsExecute, work));
    }

    private final MethodHandle preparedAvoidanceIntentsInfo;

    public void preparedAvoidanceIntentsInfo(MemorySegment work, MemorySegment ready, MemorySegment info) {
        check(intCall(preparedAvoidanceIntentsInfo, work, ready, info));
    }

    private final MethodHandle preparedAvoidanceIntentsDestroy;

    public void preparedAvoidanceIntentsDestroy(MemorySegment work) {
        check(intCall(preparedAvoidanceIntentsDestroy, work));
    }

    private final MethodHandle avoidanceRetainPreparedIntents;

    public void avoidanceRetainPreparedIntents(MemorySegment system, MemorySegment work, MemorySegment retained) {
        check(intCall(avoidanceRetainPreparedIntents, system, work, retained));
    }

    private final MethodHandle avoidanceAdmitPreparedIntents;

    public void avoidanceAdmitPreparedIntents(
            MemorySegment system,
            MemorySegment work,
            MemorySegment sources,
            long count,
            MemorySegment settings,
            long elapsed,
            MemorySegment info) {
        check(intCall(avoidanceAdmitPreparedIntents, system, work, sources, count, settings, elapsed, info));
    }

    private final MethodHandle avoidanceStepIntents;

    public void avoidanceStepIntents(
            MemorySegment system, MemorySegment sources, long count, MemorySegment settings, MemorySegment output) {
        check(intCall(avoidanceStepIntents, system, sources, count, settings, output));
    }

    private final MethodHandle trafficCompareForecasts;

    public void trafficCompareForecasts(
            MemorySegment current,
            MemorySegment candidate,
            MemorySegment traffic,
            MemorySegment settings,
            MemorySegment execution,
            MemorySegment output) {
        check(intCall(trafficCompareForecasts, current, candidate, traffic, settings, execution, output));
    }

    private final MethodHandle avoidanceMotionState;

    public void avoidanceMotionState(MemorySegment value, long agent, MemorySegment output) {
        check(intCall(avoidanceMotionState, value, agent, output));
    }

    private final MethodHandle cancellationCreate;

    public void cancellationCreate(MemorySegment output) {
        check(intCall(cancellationCreate, output));
    }

    private final MethodHandle cancellationCancel;

    public void cancellationCancel(MemorySegment value) {
        check(intCall(cancellationCancel, value));
    }

    private final MethodHandle cancellationDestroy;

    public void cancellationDestroy(MemorySegment value) {
        voidCall(cancellationDestroy, value);
    }

    private final MethodHandle movingFormationStep;

    public void movingFormationStep(
            MemorySegment value,
            long point,
            MemorySegment observations,
            long count,
            MemorySegment table,
            long revision,
            MemorySegment execution,
            MemorySegment info,
            MemorySegment next_states,
            MemorySegment next_commands) {
        check(intCall(
                movingFormationStep,
                value,
                point,
                observations,
                count,
                table,
                revision,
                execution,
                info,
                next_states,
                next_commands));
    }

    private final MethodHandle trajectorySampleSpan;

    public void trajectorySampleSpan(MemorySegment trajectory, long span, float parameter, MemorySegment output) {
        check(intCall(trajectorySampleSpan, trajectory, span, parameter, output));
    }

    private final MethodHandle enginePrepareMovingFormation;

    public void enginePrepareMovingFormation(
            MemorySegment engine,
            MemorySegment table,
            MemorySegment observations,
            long count,
            MemorySegment frames,
            long frameCount,
            MemorySegment settings,
            MemorySegment output) {
        check(intCall(
                enginePrepareMovingFormation,
                engine,
                table,
                observations,
                count,
                frames,
                frameCount,
                settings,
                output));
    }

    private final MethodHandle engineUpdateMovingFormation;

    public void engineUpdateMovingFormation(
            MemorySegment engine,
            MemorySegment program,
            MemorySegment observations,
            long count,
            MemorySegment execution,
            MemorySegment info,
            MemorySegment next_states,
            MemorySegment next_commands) {
        check(intCall(
                engineUpdateMovingFormation,
                engine,
                program,
                observations,
                count,
                execution,
                info,
                next_states,
                next_commands));
    }

    private final MethodHandle avoidanceObserveMotion;

    public void avoidanceObserveMotion(
            MemorySegment value, long agent, MemorySegment profile, MemorySegment state, MemorySegment settings) {
        check(intCall(avoidanceObserveMotion, value, agent, profile, state, settings));
    }

    private final MethodHandle avoidanceUpdateMotion;

    public void avoidanceUpdateMotion(MemorySegment value, long agent, MemorySegment state) {
        check(intCall(avoidanceUpdateMotion, value, agent, state));
    }

    private final MethodHandle avoidanceClearMotion;

    public void avoidanceClearMotion(MemorySegment value, long agent) {
        check(intCall(avoidanceClearMotion, value, agent));
    }

    private final MethodHandle avoidanceLastStep;

    public void avoidanceLastStep(MemorySegment value, MemorySegment output) {
        check(intCall(avoidanceLastStep, value, output));
    }

    private final MethodHandle movingFormationCopyOffsets;

    public void movingFormationCopyOffsets(MemorySegment value, long first, long count, MemorySegment output) {
        check(intCall(movingFormationCopyOffsets, value, first, count, output));
    }

    private final MethodHandle computeCapabilities;

    public void computeCapabilities(int backend, int algorithm, MemorySegment output) {
        check(intCall(computeCapabilities, backend, algorithm, output));
    }

    private final MethodHandle engineAgentCreateConfigured;

    public void engineAgentCreateConfigured(
            MemorySegment engine,
            MemorySegment agent,
            MemorySegment movement,
            MemorySegment observation,
            MemorySegment output) {
        check(intCall(engineAgentCreateConfigured, engine, agent, movement, observation, output));
    }

    private final MethodHandle engineSetCongestion;
    private final MethodHandle congestionCollect;
    private final MethodHandle engineCollectCongestion;
    private final MethodHandle engineSetReservationExecution;
    private final MethodHandle engineReservationExecutionStatus;
    private final MethodHandle engineRecoverReservations;
    private final MethodHandle engineReplanReservations;
    private final MethodHandle engineNavigateReservations;
    private final MethodHandle engineNavigateFormation;

    private final MethodHandle movingFormationBuild,
            movingFormationDestroy,
            movingFormationInfo,
            movingFormationCopyFrames,
            movingFormationCopyTracks,
            movingFormationCopyPoints;

    public void movingFormationBuild(
            MemorySegment settings,
            MemorySegment agents,
            long agentCount,
            MemorySegment guide,
            long frameCount,
            MemorySegment table,
            long revision,
            MemorySegment output) {
        check(intCall(movingFormationBuild, settings, agents, agentCount, guide, frameCount, table, revision, output));
    }

    public void movingFormationDestroy(MemorySegment value) {
        voidCall(movingFormationDestroy, value);
    }

    public void movingFormationInfo(MemorySegment value, MemorySegment info) {
        check(intCall(movingFormationInfo, value, info));
    }

    public void movingFormationCopyFrames(MemorySegment value, long first, long count, MemorySegment output) {
        check(intCall(movingFormationCopyFrames, value, first, count, output));
    }

    public void movingFormationCopyTracks(MemorySegment value, long first, long count, MemorySegment output) {
        check(intCall(movingFormationCopyTracks, value, first, count, output));
    }

    public void movingFormationCopyPoints(
            MemorySegment value, long track, long first, long count, MemorySegment output) {
        check(intCall(movingFormationCopyPoints, value, track, first, count, output));
    }

    private final MethodHandle formationLayout;
    private final MethodHandle engineReconsiderReservations;

    public void engineReconsiderReservations(
            boolean models,
            MemorySegment engine,
            MemorySegment table,
            MemorySegment observations,
            long count,
            MemorySegment traffic,
            MemorySegment recovery,
            MemorySegment current,
            MemorySegment candidate,
            MemorySegment info) {
        NativeCallbackOwner.invoke(() -> {
            check(intCall(
                    models ? engineModelReconsiderReservations : engineReconsiderReservations,
                    engine,
                    table,
                    observations,
                    count,
                    traffic,
                    recovery,
                    current,
                    candidate,
                    info));

            return null;
        });
    }

    public void formationLayout(
            MemorySegment settings,
            MemorySegment frame,
            long count,
            float radius,
            MemorySegment info,
            MemorySegment slots,
            long capacity) {
        check(intCall(formationLayout, settings, frame, count, radius, info, slots, capacity));
    }

    private final MethodHandle engineSetBraking;

    public void engineSetBraking(MemorySegment engine, MemorySegment agent, boolean braking) {
        check(intCall(engineSetBraking, engine, agent, braking ? 1 : 0));
    }

    private final MethodHandle engineSetTraffic;
    private final MethodHandle engineGetTraffic;

    public void engineSetTraffic(MemorySegment engine, MemorySegment agent, MemorySegment config) {
        check(intCall(engineSetTraffic, engine, agent, config));
    }

    public void engineGetTraffic(MemorySegment engine, MemorySegment agent, MemorySegment output) {
        check(intCall(engineGetTraffic, engine, agent, output));
    }

    public void engineRecoverReservations(
            boolean models,
            MemorySegment engine,
            MemorySegment table,
            MemorySegment observations,
            long count,
            MemorySegment settings,
            MemorySegment schedules,
            long scheduleCapacity,
            MemorySegment points,
            long pointCapacity,
            MemorySegment info) {
        NativeCallbackOwner.invoke(() -> {
            check(intCall(
                    models ? engineModelRecoverReservations : engineRecoverReservations,
                    engine,
                    table,
                    observations,
                    count,
                    settings,
                    schedules,
                    scheduleCapacity,
                    points,
                    pointCapacity,
                    info));

            return null;
        });
    }

    public void engineReplanReservations(
            boolean models,
            MemorySegment engine,
            MemorySegment table,
            MemorySegment observations,
            long count,
            MemorySegment settings,
            MemorySegment schedules,
            long scheduleCapacity,
            MemorySegment points,
            long pointCapacity,
            MemorySegment info) {
        NativeCallbackOwner.invoke(() -> {
            check(intCall(
                    models ? engineModelReplanReservations : engineReplanReservations,
                    engine,
                    table,
                    observations,
                    count,
                    settings,
                    schedules,
                    scheduleCapacity,
                    points,
                    pointCapacity,
                    info));

            return null;
        });
    }

    public void engineNavigateReservations(
            boolean models,
            MemorySegment engine,
            MemorySegment table,
            MemorySegment observations,
            long count,
            MemorySegment destinations,
            MemorySegment settings,
            MemorySegment schedules,
            long scheduleCapacity,
            MemorySegment points,
            long pointCapacity,
            MemorySegment info) {
        NativeCallbackOwner.invoke(() -> {
            check(intCall(
                    models ? engineModelNavigateReservations : engineNavigateReservations,
                    engine,
                    table,
                    observations,
                    count,
                    destinations,
                    settings,
                    schedules,
                    scheduleCapacity,
                    points,
                    pointCapacity,
                    info));

            return null;
        });
    }

    public void engineNavigateFormation(
            boolean models,
            MemorySegment engine,
            MemorySegment table,
            MemorySegment observations,
            long count,
            MemorySegment frame,
            MemorySegment formation,
            MemorySegment slots,
            long slotCount,
            MemorySegment recovery,
            MemorySegment placement,
            MemorySegment assignments,
            long assignmentCapacity,
            MemorySegment schedules,
            long scheduleCapacity,
            MemorySegment points,
            long pointCapacity,
            MemorySegment info) {
        NativeCallbackOwner.invoke(() -> {
            check(intCall(
                    models ? engineModelNavigateFormation : engineNavigateFormation,
                    engine,
                    table,
                    observations,
                    count,
                    frame,
                    formation,
                    slots,
                    slotCount,
                    recovery,
                    placement,
                    assignments,
                    assignmentCapacity,
                    schedules,
                    scheduleCapacity,
                    points,
                    pointCapacity,
                    info));

            return null;
        });
    }

    private final MethodHandle engineReservationTrajectory;

    public void engineReservationTrajectory(
            MemorySegment engine,
            MemorySegment agent,
            MemorySegment initial,
            MemorySegment settings,
            MemorySegment points,
            long capacity,
            MemorySegment count,
            MemorySegment terminal,
            MemorySegment steps,
            MemorySegment status) {
        check(intCall(
                engineReservationTrajectory,
                engine,
                agent,
                initial,
                settings,
                points,
                capacity,
                count,
                terminal,
                steps,
                status));
    }

    public void engineSetReservationExecution(
            MemorySegment engine,
            MemorySegment agent,
            MemorySegment table,
            long revision,
            long identity,
            float radius,
            MemorySegment offset) {
        check(intCall(engineSetReservationExecution, engine, agent, table, revision, identity, radius, offset));
    }

    public void engineReservationExecutionStatus(MemorySegment engine, MemorySegment agent, MemorySegment output) {
        check(intCall(engineReservationExecutionStatus, engine, agent, output));
    }

    public void congestionCollect(
            MemorySegment source,
            long domain,
            long identity,
            long revision,
            double seconds,
            MemorySegment rows,
            long count) {
        check(intCall(congestionCollect, source, domain, identity, revision, seconds, rows, count));
    }

    public void engineCollectCongestion(
            MemorySegment engine,
            MemorySegment source,
            long domain,
            long identity,
            long revision,
            double seconds,
            float padding,
            float pressure) {
        check(intCall(engineCollectCongestion, engine, source, domain, identity, revision, seconds, padding, pressure));
    }

    public void engineSetCongestion(MemorySegment engine, MemorySegment congestion) {
        check(intCall(engineSetCongestion, engine, congestion));
    }

    private final MethodHandle formationCreate;

    public void formationCreate(MemorySegment settings, MemorySegment output) {
        check(intCall(formationCreate, settings, output));
    }

    private final MethodHandle formationDestroy;

    public void formationDestroy(MemorySegment value) {
        voidCall(formationDestroy, value);
    }

    private final MethodHandle formationFrame;

    public void formationFrame(MemorySegment value, MemorySegment frame) {
        check(intCall(formationFrame, value, frame));
    }

    private final MethodHandle formationAdd;

    public void formationAdd(MemorySegment value, MemorySegment agent) {
        check(intCall(formationAdd, value, agent));
    }

    private final MethodHandle formationSlots;

    public void formationSlots(MemorySegment value, MemorySegment slots, long count) {
        check(intCall(formationSlots, value, slots, count));
    }

    private final MethodHandle formationCosts;

    public void formationCosts(MemorySegment value, MemorySegment costs, long count) {
        check(intCall(formationCosts, value, costs, count));
    }

    private final MethodHandle formationNext;

    public void formationNext(MemorySegment value) {
        check(intCall(formationNext, value));
    }

    private final MethodHandle formationExecute;

    public void formationExecute(MemorySegment value, double timeoutSeconds) {
        check(intCall(formationExecute, value, timeoutSeconds));
    }

    private final MethodHandle formationCancel;

    public void formationCancel(MemorySegment value) {
        voidCall(formationCancel, value);
    }

    private final MethodHandle formationInfo;

    public void formationInfo(MemorySegment value, MemorySegment output) {
        check(intCall(formationInfo, value, output));
    }

    private final MethodHandle formationCopyAssignments;

    public void formationCopyAssignments(MemorySegment value, long first, long count, MemorySegment output) {
        check(intCall(formationCopyAssignments, value, first, count, output));
    }

    private final MethodHandle mapfCopySteps;

    public void mapfCopySteps(MemorySegment value, long route, long first, long count, MemorySegment output) {
        check(intCall(mapfCopySteps, value, route, first, count, output));
    }

    private final MethodHandle mapfCreate;

    public void mapfCreate(MemorySegment graph, MemorySegment settings, MemorySegment output) {
        check(intCall(mapfCreate, graph, settings, output));
    }

    private final MethodHandle mapfDestroy;

    public void mapfDestroy(MemorySegment value) {
        voidCall(mapfDestroy, value);
    }

    private final MethodHandle mapfAdd;

    public void mapfAdd(MemorySegment value, MemorySegment agent) {
        check(intCall(mapfAdd, value, agent));
    }

    private final MethodHandle mapfExecute;

    public void mapfExecute(MemorySegment value, double timeoutSeconds) {
        check(intCall(mapfExecute, value, timeoutSeconds));
    }

    private final MethodHandle mapfCancel;

    public void mapfCancel(MemorySegment value) {
        voidCall(mapfCancel, value);
    }

    private final MethodHandle mapfInfo;

    public void mapfInfo(MemorySegment value, MemorySegment info) {
        check(intCall(mapfInfo, value, info));
    }

    private final MethodHandle mapfRouteInfo;

    public void mapfRouteInfo(MemorySegment value, long route, MemorySegment info) {
        check(intCall(mapfRouteInfo, value, route, info));
    }

    private final MethodHandle mapfCopyPoints;

    public void mapfCopyPoints(MemorySegment value, long route, long first, long count, MemorySegment output) {
        check(intCall(mapfCopyPoints, value, route, first, count, output));
    }

    private final MethodHandle incrementalCreate;

    public void incrementalCreate(MemorySegment graph, MemorySegment settings, MemorySegment output) {
        check(intCall(incrementalCreate, graph, settings, output));
    }

    private final MethodHandle incrementalDestroy;

    public void incrementalDestroy(MemorySegment value) {
        voidCall(incrementalDestroy, value);
    }

    private final MethodHandle incrementalRefresh;

    public void incrementalRefresh(MemorySegment value, long goal, MemorySegment info) {
        check(intCall(incrementalRefresh, value, goal, info));
    }

    private final MethodHandle incrementalFind;

    public void incrementalFind(MemorySegment value, long start, MemorySegment route, MemorySegment info) {
        check(intCall(incrementalFind, value, start, route, info));
    }

    private final MethodHandle incrementalFlow;

    public void incrementalFlow(MemorySegment value, MemorySegment output) {
        check(intCall(incrementalFlow, value, output));
    }

    private final MethodHandle incrementalInfo;

    public void incrementalInfo(MemorySegment value, MemorySegment info) {
        check(intCall(incrementalInfo, value, info));
    }

    private final MethodHandle flowDestroy;

    public void flowDestroy(MemorySegment value) {
        voidCall(flowDestroy, value);
    }

    private final MethodHandle flowInfo;

    public void flowInfo(MemorySegment value, MemorySegment info) {
        check(intCall(flowInfo, value, info));
    }

    private final MethodHandle flowCopyEntries;

    public void flowCopyEntries(MemorySegment value, long first, long count, MemorySegment output) {
        check(intCall(flowCopyEntries, value, first, count, output));
    }

    private final MethodHandle streamingResidency;
    private final MethodHandle streamingResidencyHint;
    private final MethodHandle streamingInvokerVelocity;
    private final MethodHandle surfaceStreamingResidency;
    private final MethodHandle surfaceStreamingResidencyHint;
    private final MethodHandle surfaceStreamingInvokerVelocity;
    private final MethodHandle congestionCreate;

    public void congestionCreate(MemorySegment settings, MemorySegment output) {
        check(intCall(congestionCreate, settings, output));
    }

    private final MethodHandle congestionDestroy;

    public void congestionDestroy(MemorySegment value) {
        voidCall(congestionDestroy, value);
    }

    private final MethodHandle congestionAdvance;

    public void congestionAdvance(MemorySegment value, long domain, long source, long revision, double seconds) {
        check(intCall(congestionAdvance, value, domain, source, revision, seconds));
    }

    private final MethodHandle congestionObserve;

    public void congestionObserve(MemorySegment value, long id, MemorySegment bounds, float pressure) {
        check(intCall(congestionObserve, value, id, bounds, pressure));
    }

    private final MethodHandle congestionCapture;

    public void congestionCapture(MemorySegment value, MemorySegment base, MemorySegment output) {
        check(intCall(congestionCapture, value, base, output));
    }

    private final MethodHandle congestionObservations;

    public void congestionObservations(MemorySegment value, MemorySegment output, long capacity, MemorySegment count) {
        check(intCall(congestionObservations, value, output, capacity, count));
    }

    private final MethodHandle reservationsCreate;

    public void reservationsCreate(MemorySegment settings, MemorySegment output) {
        check(intCall(reservationsCreate, settings, output));
    }

    private final MethodHandle reservationsDestroy;

    public void reservationsDestroy(MemorySegment value) {
        voidCall(reservationsDestroy, value);
    }

    private final MethodHandle reservationsAdvance;

    public void reservationsAdvance(MemorySegment value, long revision, double seconds, MemorySegment status) {
        check(intCall(reservationsAdvance, value, revision, seconds, status));
    }

    private final MethodHandle reservationsRelease;

    public void reservationsRelease(MemorySegment value, long revision, long agent, MemorySegment status) {
        check(intCall(reservationsRelease, value, revision, agent, status));
    }

    private final MethodHandle reservationsCheck;

    public void reservationsCheck(
            MemorySegment value,
            long revision,
            long agent,
            float radius,
            MemorySegment points,
            long count,
            MemorySegment output) {
        check(intCall(reservationsCheck, value, revision, agent, radius, points, count, output));
    }

    private final MethodHandle reservationsReserve;
    private final MethodHandle reservationsReserveAll;
    private final MethodHandle reservationsSample;
    private final MethodHandle reservationsCheckStep;

    public void reservationsSample(
            MemorySegment value, long revision, long agent, double seconds, MemorySegment output) {
        check(intCall(reservationsSample, value, revision, agent, seconds, output));
    }

    public void reservationsCheckStep(
            MemorySegment value,
            long revision,
            long agent,
            float radius,
            MemorySegment from,
            MemorySegment to,
            MemorySegment output) {
        check(intCall(reservationsCheckStep, value, revision, agent, radius, from, to, output));
    }

    public void reservationsReserveAll(
            MemorySegment value, long revision, MemorySegment requests, long count, MemorySegment output) {
        check(intCall(reservationsReserveAll, value, revision, requests, count, output));
    }

    public void reservationsReserve(
            MemorySegment value,
            long revision,
            long agent,
            float radius,
            MemorySegment points,
            long count,
            MemorySegment output) {
        check(intCall(reservationsReserve, value, revision, agent, radius, points, count, output));
    }

    private final MethodHandle reservationsSchedule;

    public void reservationsSchedule(
            MemorySegment value,
            long revision,
            long agent,
            float radius,
            MemorySegment points,
            long count,
            MemorySegment scheduled,
            long capacity,
            MemorySegment scheduledCount,
            MemorySegment delaySeconds,
            MemorySegment attempts,
            MemorySegment output) {
        check(intCall(
                reservationsSchedule,
                value,
                revision,
                agent,
                radius,
                points,
                count,
                scheduled,
                capacity,
                scheduledCount,
                delaySeconds,
                attempts,
                output));
    }

    private final MethodHandle reservationsInfo;

    public void reservationsInfo(MemorySegment value, MemorySegment output) {
        check(intCall(reservationsInfo, value, output));
    }

    private final MethodHandle batchCreate;
    private final MethodHandle batchAdd;
    private final MethodHandle batchExecute;
    private final MethodHandle batchCancel;
    private final MethodHandle batchCount;
    private final MethodHandle batchResult;
    private final MethodHandle batchDestroy;
    private final MethodHandle groundCaptureProvider;

    public MemorySegment batchCreate(MemorySegment provider, MemorySegment settings, Arena arena) {
        return outputHandle(batchCreate, "batch_create", arena, provider, settings);
    }

    public void batchAdd(MemorySegment value, MemorySegment query) {
        check(intCall(batchAdd, value, query));
    }

    public void batchExecute(MemorySegment value) {
        check(intCall(batchExecute, value));
    }

    public void batchCancel(MemorySegment value) {
        voidCall(batchCancel, value);
    }

    public void batchCount(MemorySegment value, MemorySegment out) {
        check(intCall(batchCount, value, out));
    }

    public void batchResult(MemorySegment value, long index, MemorySegment status, MemorySegment path) {
        check(intCall(batchResult, value, index, status, path));
    }

    public void batchDestroy(MemorySegment value) {
        voidCall(batchDestroy, value);
    }

    public MemorySegment groundCaptureProvider(MemorySegment value, Arena arena) {
        return outputHandle(groundCaptureProvider, "ground_capture_provider", arena, value);
    }

    private final MethodHandle volumeSpatialQueries;

    public MemorySegment volumeSpatialQueries(MemorySegment volume, Arena arena) {
        return outputHandle(volumeSpatialQueries, "volume_spatial_queries", arena, volume);
    }

    private final MethodHandle providerSpatialQueries;

    public MemorySegment providerSpatialQueries(MemorySegment provider, Arena arena) {
        return outputHandle(providerSpatialQueries, "provider_spatial_queries", arena, provider);
    }

    private final MethodHandle spatialDestroy;

    public void spatialDestroy(MemorySegment value) {
        voidCall(spatialDestroy, value);
    }

    private final MethodHandle spatialNavigable;

    public void spatialNavigable(MemorySegment value, MemorySegment point, float radius, MemorySegment output) {
        check(intCall(spatialNavigable, value, point, radius, output));
    }

    private final MethodHandle spatialNavigableBatch;

    public void spatialNavigableBatch(
            MemorySegment value, MemorySegment points, long count, float radius, MemorySegment output) {
        check(intCall(spatialNavigableBatch, value, points, count, radius, output));
    }

    private final MethodHandle spatialProject;

    public void spatialProject(MemorySegment value, MemorySegment point, MemorySegment settings, MemorySegment output) {
        check(intCall(spatialProject, value, point, settings, output));
    }

    private final MethodHandle spatialProjectBatch;

    public void spatialProjectBatch(
            MemorySegment value, MemorySegment points, long count, MemorySegment settings, MemorySegment output) {
        check(intCall(spatialProjectBatch, value, points, count, settings, output));
    }

    private final MethodHandle spatialRandom;

    public void spatialRandom(
            MemorySegment value,
            MemorySegment region,
            long requested_count,
            MemorySegment settings,
            MemorySegment output,
            MemorySegment count) {
        check(intCall(spatialRandom, value, region, requested_count, settings, output, count));
    }

    private final MethodHandle spatialTrace;

    public MemorySegment spatialTrace(MemorySegment source, MemorySegment query, Arena arena) {
        return outputHandle(spatialTrace, "spatial_trace", arena, source, query);
    }

    private final MethodHandle spatialTraceMany;

    public MemorySegment spatialTraceMany(MemorySegment sources, long count, MemorySegment query, Arena arena) {
        return outputHandle(spatialTraceMany, "spatial_trace_many", arena, sources, count, query);
    }

    private final MethodHandle raycastDestroy;

    public void raycastDestroy(MemorySegment result) {
        voidCall(raycastDestroy, result);
    }

    private final MethodHandle raycastInfo;

    public void raycastInfo(MemorySegment result, MemorySegment output) {
        check(intCall(raycastInfo, result, output));
    }

    private final MethodHandle raycastTraversal;

    public void raycastTraversal(MemorySegment result, int hit_only, long first, long count, MemorySegment output) {
        check(intCall(raycastTraversal, result, hit_only, first, count, output));
    }

    private final MethodHandle spatialCone;

    public MemorySegment spatialCone(MemorySegment source, MemorySegment query, Arena arena) {
        return outputHandle(spatialCone, "spatial_cone", arena, source, query);
    }

    private final MethodHandle spatialConeMany;

    public MemorySegment spatialConeMany(MemorySegment sources, long count, MemorySegment query, Arena arena) {
        return outputHandle(spatialConeMany, "spatial_cone_many", arena, sources, count, query);
    }

    private final MethodHandle coneDestroy;

    public void coneDestroy(MemorySegment result) {
        voidCall(coneDestroy, result);
    }

    private final MethodHandle coneInfo;

    public void coneInfo(MemorySegment result, MemorySegment output) {
        check(intCall(coneInfo, result, output));
    }

    private final MethodHandle coneVoxels;

    public void coneVoxels(MemorySegment result, long first, long count, MemorySegment output) {
        check(intCall(coneVoxels, result, first, count, output));
    }

    private final MethodHandle spatialPathLength;

    public void spatialPathLength(MemorySegment source, MemorySegment query, MemorySegment output) {
        check(intCall(spatialPathLength, source, query, output));
    }

    private final MethodHandle spatialPathLengths;

    public void spatialPathLengths(
            MemorySegment source, MemorySegment query, MemorySegment goals, long count, MemorySegment output) {
        check(intCall(spatialPathLengths, source, query, goals, count, output));
    }

    private final MethodHandle spatialRandomReachable;

    public void spatialRandomReachable(
            MemorySegment source,
            MemorySegment query,
            MemorySegment region,
            long requested_count,
            MemorySegment settings,
            MemorySegment output,
            MemorySegment count) {
        check(intCall(spatialRandomReachable, source, query, region, requested_count, settings, output, count));
    }

    private final MethodHandle pathSample;

    public MemorySegment pathSample(MemorySegment path, float spacing, long maximum_samples, Arena arena) {
        return outputHandle(pathSample, "path_sample", arena, path, spacing, maximum_samples);
    }

    private final MethodHandle pathSamplesDestroy;

    public void pathSamplesDestroy(MemorySegment samples) {
        voidCall(pathSamplesDestroy, samples);
    }

    private final MethodHandle pathSamplesCount;

    public void pathSamplesCount(MemorySegment samples, MemorySegment count) {
        check(intCall(pathSamplesCount, samples, count));
    }

    private final MethodHandle pathSamplesCopy;

    public void pathSamplesCopy(MemorySegment samples, long first, long count, MemorySegment output) {
        check(intCall(pathSamplesCopy, samples, first, count, output));
    }

    private final MethodHandle tacticalCreate;

    public MemorySegment tacticalCreate(MemorySegment source, MemorySegment settings, Arena arena) {
        return outputHandle(tacticalCreate, "tactical_create", arena, source, settings);
    }

    private final MethodHandle tacticalDestroy;

    public void tacticalDestroy(MemorySegment result) {
        voidCall(tacticalDestroy, result);
    }

    private final MethodHandle tacticalInfo;

    public void tacticalInfo(MemorySegment result, MemorySegment output) {
        check(intCall(tacticalInfo, result, output));
    }

    private final MethodHandle tacticalMessage;

    public void tacticalMessage(MemorySegment result, MemorySegment output, long capacity, MemorySegment count) {
        check(intCall(tacticalMessage, result, output, capacity, count));
    }

    private final MethodHandle tacticalRegion;

    public void tacticalRegion(MemorySegment result, long index, MemorySegment output) {
        check(intCall(tacticalRegion, result, index, output));
    }

    private final MethodHandle tacticalRegionIndices;

    public void tacticalRegionIndices(
            MemorySegment result, long index, int visible, long first, long count, MemorySegment output) {
        check(intCall(tacticalRegionIndices, result, index, visible, first, count, output));
    }

    private final MethodHandle tacticalFindBest;

    public void tacticalFindBest(
            MemorySegment result, MemorySegment query, MemorySegment output, long capacity, MemorySegment count) {
        check(intCall(tacticalFindBest, result, query, output, capacity, count));
    }

    private final MethodHandle trackerCreate;

    public MemorySegment trackerCreate(MemorySegment source, MemorySegment settings, Arena arena) {
        return outputHandle(trackerCreate, "tracker_create", arena, source, settings);
    }

    private final MethodHandle trackerDestroy;

    public void trackerDestroy(MemorySegment tracker) {
        voidCall(trackerDestroy, tracker);
    }

    private final MethodHandle trackerUpdate;

    public void trackerUpdate(
            MemorySegment tracker,
            MemorySegment trajectory,
            MemorySegment agent,
            MemorySegment target,
            MemorySegment output) {
        check(intCall(trackerUpdate, tracker, trajectory, agent, target, output));
    }

    private final MethodHandle trackerInfo;

    public void trackerInfo(MemorySegment tracker, MemorySegment output) {
        check(intCall(trackerInfo, tracker, output));
    }

    private final MethodHandle trackerReset;

    public void trackerReset(MemorySegment tracker) {
        check(intCall(trackerReset, tracker));
    }

    private final MethodHandle navigatorCreate;

    public MemorySegment navigatorCreate(
            MemorySegment world,
            MemorySegment scheduler,
            MemorySegment modifiers,
            MemorySegment agent,
            MemorySegment controller,
            Arena arena) {
        return outputHandle(navigatorCreate, "navigator_create", arena, world, scheduler, modifiers, agent, controller);
    }

    private final MethodHandle navigatorDestroy;

    public void navigatorDestroy(MemorySegment navigator) {
        voidCall(navigatorDestroy, navigator);
    }

    private final MethodHandle navigatorRequest;

    public void navigatorRequest(
            MemorySegment navigator,
            int kind,
            MemorySegment position,
            MemorySegment destinations,
            long count,
            MemorySegment settings,
            MemorySegment output) {
        check(intCall(navigatorRequest, navigator, kind, position, destinations, count, settings, output));
    }

    private final MethodHandle navigatorUpdateTarget;

    public void navigatorUpdateTarget(MemorySegment navigator, MemorySegment target, MemorySegment accepted) {
        check(intCall(navigatorUpdateTarget, navigator, target, accepted));
    }

    private final MethodHandle navigatorAppendDestination;

    public void navigatorAppendDestination(MemorySegment navigator, MemorySegment destination, MemorySegment accepted) {
        check(intCall(navigatorAppendDestination, navigator, destination, accepted));
    }

    private final MethodHandle navigatorLookTarget;

    public void navigatorLookTarget(MemorySegment navigator, MemorySegment target, MemorySegment accepted) {
        check(intCall(navigatorLookTarget, navigator, target, accepted));
    }

    private final MethodHandle navigatorStop;

    public void navigatorStop(MemorySegment navigator, MemorySegment accepted) {
        check(intCall(navigatorStop, navigator, accepted));
    }

    private final MethodHandle navigatorCancel;

    public void navigatorCancel(MemorySegment navigator, MemorySegment accepted) {
        check(intCall(navigatorCancel, navigator, accepted));
    }

    private final MethodHandle navigatorReset;

    public void navigatorReset(MemorySegment navigator) {
        check(intCall(navigatorReset, navigator));
    }

    private final MethodHandle navigatorUpdate;

    public void navigatorUpdate(MemorySegment navigator, MemorySegment state, float delta_time, MemorySegment output) {
        check(intCall(navigatorUpdate, navigator, state, delta_time, output));
    }

    private final MethodHandle navigatorInfo;

    public void navigatorInfo(MemorySegment navigator, MemorySegment output) {
        check(intCall(navigatorInfo, navigator, output));
    }

    private final MethodHandle navigatorDrainEvents;

    public MemorySegment navigatorDrainEvents(MemorySegment navigator, Arena arena) {
        return outputHandle(navigatorDrainEvents, "navigator_drain_events", arena, navigator);
    }

    private final MethodHandle navigatorEventsDestroy;

    public void navigatorEventsDestroy(MemorySegment events) {
        voidCall(navigatorEventsDestroy, events);
    }

    private final MethodHandle navigatorEventsCount;

    public void navigatorEventsCount(MemorySegment events, MemorySegment count) {
        check(intCall(navigatorEventsCount, events, count));
    }

    private final MethodHandle navigatorEvent;

    public void navigatorEvent(MemorySegment events, long index, MemorySegment output) {
        check(intCall(navigatorEvent, events, index, output));
    }

    private final MethodHandle navigatorEventMessage;

    public void navigatorEventMessage(
            MemorySegment events, long index, MemorySegment output, long capacity, MemorySegment count) {
        check(intCall(navigatorEventMessage, events, index, output, capacity, count));
    }

    private final MethodHandle inspectionCreate;

    public MemorySegment inspectionCreate(MemorySegment info, MemorySegment primitives, long count, Arena arena) {
        return outputHandle(inspectionCreate, "inspection_create", arena, info, primitives, count);
    }

    private final MethodHandle constraintCreate;

    public MemorySegment constraintCreate(MemorySegment settings, Arena arena) {
        return outputHandle(constraintCreate, "constraint_create", arena, settings);
    }

    private final MethodHandle constraintRetain;

    public MemorySegment constraintRetain(MemorySegment source, Arena arena) {
        return outputHandle(constraintRetain, "constraint_retain", arena, source);
    }

    private final MethodHandle spatialEvaluateSegment;

    public void spatialEvaluateSegment(MemorySegment source, MemorySegment query, MemorySegment output) {
        check(intCall(spatialEvaluateSegment, source, query, output));
    }

    private final MethodHandle spatialValidatePath;

    public void spatialValidatePath(
            MemorySegment source, MemorySegment path, MemorySegment query, MemorySegment output) {
        check(intCall(spatialValidatePath, source, path, query, output));
    }

    private final MethodHandle spatialProcessPath;

    public MemorySegment spatialProcessPath(
            MemorySegment source, MemorySegment path, MemorySegment query, Arena arena) {
        return outputHandle(spatialProcessPath, "spatial_process_path", arena, source, path, query);
    }

    private final MethodHandle semanticCreate;

    public MemorySegment semanticCreate(Arena arena) {
        return outputHandle(semanticCreate, "semantic_create", arena);
    }

    private final MethodHandle semanticDestroy;

    public void semanticDestroy(MemorySegment value) {
        voidCall(semanticDestroy, value);
    }

    private final MethodHandle semanticPut;

    public void semanticPut(MemorySegment value, MemorySegment area, MemorySegment output) {
        check(intCall(semanticPut, value, area, output));
    }

    private final MethodHandle semanticRemove;

    public void semanticRemove(MemorySegment value, long id) {
        check(intCall(semanticRemove, value, id));
    }

    private final MethodHandle semanticClear;

    public void semanticClear(MemorySegment value) {
        check(intCall(semanticClear, value));
    }

    private final MethodHandle semanticRevision;

    public void semanticRevision(MemorySegment value, MemorySegment output) {
        check(intCall(semanticRevision, value, output));
    }

    private final MethodHandle semanticSnapshot;

    public MemorySegment semanticSnapshot(MemorySegment value, Arena arena) {
        return outputHandle(semanticSnapshot, "semantic_snapshot", arena, value);
    }

    private final MethodHandle semanticSnapshotDestroy;

    public void semanticSnapshotDestroy(MemorySegment value) {
        voidCall(semanticSnapshotDestroy, value);
    }

    private final MethodHandle semanticSnapshotInfo;

    public void semanticSnapshotInfo(MemorySegment value, MemorySegment revision, MemorySegment count) {
        check(intCall(semanticSnapshotInfo, value, revision, count));
    }

    private final MethodHandle semanticSnapshotArea;

    public void semanticSnapshotArea(MemorySegment value, long index, MemorySegment output) {
        check(intCall(semanticSnapshotArea, value, index, output));
    }

    private final MethodHandle semanticSnapshotFind;

    public void semanticSnapshotFind(MemorySegment value, long id, MemorySegment output) {
        check(intCall(semanticSnapshotFind, value, id, output));
    }

    private final MethodHandle semanticSnapshotResolve;

    public void semanticSnapshotResolve(MemorySegment value, MemorySegment point, MemorySegment output) {
        check(intCall(semanticSnapshotResolve, value, point, output));
    }

    private final MethodHandle semanticSnapshotAnnotate;

    public void semanticSnapshotAnnotate(
            MemorySegment value, MemorySegment path, MemorySegment output, long capacity, MemorySegment count) {
        check(intCall(semanticSnapshotAnnotate, value, path, output, capacity, count));
    }

    private final MethodHandle semanticSnapshotPolicy;

    public MemorySegment semanticSnapshotPolicy(MemorySegment value, MemorySegment settings, Arena arena) {
        return outputHandle(semanticSnapshotPolicy, "semantic_snapshot_policy", arena, value, settings);
    }

    private final MethodHandle volumeRepair;

    public MemorySegment volumeRepair(
            MemorySegment volume, MemorySegment path, MemorySegment query, MemorySegment settings, Arena arena) {
        return outputHandle(volumeRepair, "volume_repair", arena, volume, path, query, settings);
    }

    private final MethodHandle replanDestroy;

    public void replanDestroy(MemorySegment value) {
        voidCall(replanDestroy, value);
    }

    private final MethodHandle replanInfo;

    public void replanInfo(MemorySegment value, MemorySegment output) {
        check(intCall(replanInfo, value, output));
    }

    private final MethodHandle replanPath;

    public MemorySegment replanPath(MemorySegment value, Arena arena) {
        return outputHandle(replanPath, "replan_path", arena, value);
    }

    private final MethodHandle replanMessage;

    public void replanMessage(MemorySegment value, MemorySegment output, long capacity, MemorySegment count) {
        check(intCall(replanMessage, value, output, capacity, count));
    }

    private final MethodHandle constraintCallbacks;

    public void constraintCallbacks(MemorySegment owner, MemorySegment output) {
        check(intCall(constraintCallbacks, owner, output));
    }

    private final MethodHandle providerInfo;

    public void providerInfo(MemorySegment value, MemorySegment output) {
        check(intCall(providerInfo, value, output));
    }

    private final MethodHandle providerQueryCapabilities;

    public void providerQueryCapabilities(MemorySegment value, MemorySegment output) {
        check(intCall(providerQueryCapabilities, value, output));
    }

    private final MethodHandle providerInspect;

    public MemorySegment providerInspect(MemorySegment value, MemorySegment settings, Arena arena) {
        return outputHandle(providerInspect, "provider_inspect", arena, value, settings);
    }

    private final MethodHandle providerCaptureConstraint;

    public MemorySegment providerCaptureConstraint(MemorySegment value, MemorySegment path, Arena arena) {
        return outputHandle(providerCaptureConstraint, "provider_capture_constraint", arena, value, path);
    }

    private final MethodHandle constraintDestroy;

    public void constraintDestroy(MemorySegment value) {
        voidCall(constraintDestroy, value);
    }

    private final MethodHandle constraintStamp;

    public void constraintStamp(MemorySegment value, MemorySegment output) {
        check(intCall(constraintStamp, value, output));
    }

    private final MethodHandle constraintContains;

    public void constraintContains(MemorySegment value, MemorySegment point, MemorySegment output) {
        check(intCall(constraintContains, value, point, output));
    }

    private final MethodHandle constraintPermitsSegment;

    public void constraintPermitsSegment(
            MemorySegment value, MemorySegment start, MemorySegment end, float radius, MemorySegment output) {
        check(intCall(constraintPermitsSegment, value, start, end, radius, output));
    }

    private final MethodHandle constraintPreferredRoom;

    public void constraintPreferredRoom(
            MemorySegment value, MemorySegment point, float radius, float horizon, MemorySegment output) {
        check(intCall(constraintPreferredRoom, value, point, radius, horizon, output));
    }

    private final MethodHandle providerEstimate;

    public MemorySegment providerEstimate(MemorySegment value, MemorySegment query, Arena arena) {
        return outputHandle(providerEstimate, "provider_estimate", arena, value, query);
    }

    private final MethodHandle estimateDestroy;

    public void estimateDestroy(MemorySegment value) {
        voidCall(estimateDestroy, value);
    }

    private final MethodHandle estimateInfo;

    public void estimateInfo(MemorySegment value, MemorySegment output) {
        check(intCall(estimateInfo, value, output));
    }

    private final MethodHandle estimatePath;

    public MemorySegment estimatePath(MemorySegment value, Arena arena) {
        return outputHandle(estimatePath, "estimate_path", arena, value);
    }

    private final MethodHandle estimateMessage;

    public void estimateMessage(MemorySegment value, MemorySegment output, long capacity, MemorySegment count) {
        check(intCall(estimateMessage, value, output, capacity, count));
    }

    private final MethodHandle retainedBudgetCreate;

    public MemorySegment retainedBudgetCreate(long maximumBytes, Arena arena) {
        return outputHandle(retainedBudgetCreate, "retained_budget_create", arena, maximumBytes);
    }

    private final MethodHandle retainedBudgetDestroy;

    public void retainedBudgetDestroy(MemorySegment value) {
        voidCall(retainedBudgetDestroy, value);
    }

    private final MethodHandle retainedBudgetInfo;

    public void retainedBudgetInfo(MemorySegment value, MemorySegment output) {
        check(intCall(retainedBudgetInfo, value, output));
    }

    private final MethodHandle occlusionCreate;

    public MemorySegment occlusionCreate(MemorySegment volume, MemorySegment budget, Arena arena) {
        return outputHandle(occlusionCreate, "occlusion_create", arena, volume, budget);
    }

    private final MethodHandle occlusionDestroy;

    public void occlusionDestroy(MemorySegment value) {
        voidCall(occlusionDestroy, value);
    }

    private final MethodHandle occlusionUpdate;

    public void occlusionUpdate(MemorySegment value, MemorySegment voxels, long count) {
        check(intCall(occlusionUpdate, value, voxels, count));
    }

    private final MethodHandle occlusionUpdateShape;

    public void occlusionUpdateShape(
            MemorySegment value, MemorySegment shape, MemorySegment transform, long maximumVoxelTests) {
        check(intCall(occlusionUpdateShape, value, shape, transform, maximumVoxelTests));
    }

    private final MethodHandle occlusionClear;

    public void occlusionClear(MemorySegment value) {
        check(intCall(occlusionClear, value));
    }

    private final MethodHandle occlusionInfo;

    public void occlusionInfo(MemorySegment value, MemorySegment output) {
        check(intCall(occlusionInfo, value, output));
    }

    private final MethodHandle occlusionCopyVoxels;

    public void occlusionCopyVoxels(MemorySegment value, MemorySegment output, long capacity, MemorySegment count) {
        check(intCall(occlusionCopyVoxels, value, output, capacity, count));
    }

    private final MethodHandle modifiersCreate;

    public MemorySegment modifiersCreate(long maximumHistory, Arena arena) {
        return outputHandle(modifiersCreate, "modifiers_create", arena, maximumHistory);
    }

    private final MethodHandle modifiersDestroy;

    public void modifiersDestroy(MemorySegment value) {
        voidCall(modifiersDestroy, value);
    }

    private final MethodHandle modifiersAdd;

    public void modifiersAdd(MemorySegment value, MemorySegment modifier, MemorySegment output) {
        check(intCall(modifiersAdd, value, modifier, output));
    }

    private final MethodHandle modifiersUpdate;

    public void modifiersUpdate(MemorySegment value, MemorySegment modifier) {
        check(intCall(modifiersUpdate, value, modifier));
    }

    private final MethodHandle modifiersRemove;

    public void modifiersRemove(MemorySegment value, long id) {
        check(intCall(modifiersRemove, value, id));
    }

    private final MethodHandle modifiersClear;

    public void modifiersClear(MemorySegment value) {
        check(intCall(modifiersClear, value));
    }

    private final MethodHandle modifiersRevision;

    public void modifiersRevision(MemorySegment value, MemorySegment output) {
        check(intCall(modifiersRevision, value, output));
    }

    private final MethodHandle modifiersPathAffected;

    public void modifiersPathAffected(
            MemorySegment value, MemorySegment path, long sinceRevision, MemorySegment output) {
        check(intCall(modifiersPathAffected, value, path, sinceRevision, output));
    }

    private final MethodHandle modifiersSnapshot;

    public MemorySegment modifiersSnapshot(MemorySegment value, Arena arena) {
        return outputHandle(modifiersSnapshot, "modifiers_snapshot", arena, value);
    }

    private final MethodHandle modifierSnapshotDestroy;

    public void modifierSnapshotDestroy(MemorySegment value) {
        voidCall(modifierSnapshotDestroy, value);
    }

    private final MethodHandle modifierSnapshotInfo;

    public void modifierSnapshotInfo(MemorySegment value, MemorySegment output) {
        check(intCall(modifierSnapshotInfo, value, output));
    }

    private final MethodHandle modifierSnapshotVolume;

    public void modifierSnapshotVolume(MemorySegment value, long index, MemorySegment output) {
        check(intCall(modifierSnapshotVolume, value, index, output));
    }

    private final MethodHandle modifierSnapshotSample;

    public void modifierSnapshotSample(
            MemorySegment value, MemorySegment point, MemorySegment usage, MemorySegment cost) {
        check(intCall(modifierSnapshotSample, value, point, usage, cost));
    }

    private final MethodHandle modifierSnapshotPolicy;

    public MemorySegment modifierSnapshotPolicy(MemorySegment value, MemorySegment policy, Arena arena) {
        return outputHandle(modifierSnapshotPolicy, "modifier_snapshot_policy", arena, value, policy);
    }

    private final MethodHandle queryPolicyRetain;

    public MemorySegment queryPolicyRetain(MemorySegment value, Arena arena) {
        return outputHandle(queryPolicyRetain, "query_policy_retain", arena, value);
    }

    private final MethodHandle queryPolicyEvaluate;

    public void queryPolicyEvaluate(MemorySegment value, MemorySegment context, MemorySegment output) {
        check(intCall(queryPolicyEvaluate, value, context, output));
    }

    private final MethodHandle resolutionCreate,
            resolutionDestroy,
            resolutionBuild,
            resolutionFindPath,
            resolutionClear,
            resolutionInfo,
            resolutionRegion,
            resolutionProvider,
            resolutionProviderAt;

    public MemorySegment resolutionCreate(Arena arena) {
        return outputHandle(resolutionCreate, "resolution_create", arena);
    }

    public void resolutionDestroy(MemorySegment value) {
        voidCall(resolutionDestroy, value);
    }

    public void resolutionBuild(
            MemorySegment value,
            MemorySegment triangles,
            long triangleCount,
            MemorySegment regions,
            long regionCount,
            MemorySegment settings,
            MemorySegment result) {
        check(intCall(resolutionBuild, value, triangles, triangleCount, regions, regionCount, settings, result));
    }

    public MemorySegment resolutionFindPath(MemorySegment value, MemorySegment query, Arena arena) {
        return NativeCallbackOwner.invoke(
                () -> outputHandle(resolutionFindPath, "resolution_find_path", arena, value, query));
    }

    public void resolutionClear(MemorySegment value) {
        check(intCall(resolutionClear, value));
    }

    public void resolutionInfo(MemorySegment value, MemorySegment output) {
        check(intCall(resolutionInfo, value, output));
    }

    public void resolutionRegion(
            MemorySegment value, long index, MemorySegment output, MemorySegment name, long capacity) {
        check(intCall(resolutionRegion, value, index, output, name, capacity));
    }

    public MemorySegment resolutionProvider(MemorySegment value, long index, Arena arena) {
        return outputHandle(resolutionProvider, "resolution_provider", arena, value, index);
    }

    public MemorySegment resolutionProviderAt(MemorySegment value, MemorySegment point, Arena arena) {
        return outputHandle(resolutionProviderAt, "resolution_provider_at", arena, value, point);
    }

    private final MethodHandle volumeCaptureProvider, providerVolumeView;

    public MemorySegment volumeCaptureProvider(MemorySegment volume, Arena arena) {
        return outputHandle(volumeCaptureProvider, "volume_capture_provider", arena, volume);
    }

    public void providerVolumeView(MemorySegment provider, MemorySegment output) {
        check(intCall(providerVolumeView, provider, output));
    }

    private final MethodHandle surfaceStreamingCreate,
            surfaceStreamingDestroy,
            surfaceStreamingRegister,
            surfaceStreamingUnregister,
            surfaceStreamingAddInvoker,
            surfaceStreamingUpdateInvoker,
            surfaceStreamingRemoveInvoker,
            surfaceStreamingUpdate,
            surfaceStreamingClear,
            surfaceStreamingRebuild,
            surfaceStreamingFindPath,
            surfaceStreamingProject,
            surfaceStreamingTile,
            surfaceStreamingStats,
            surfaceLoadComplete;

    public MemorySegment surfaceStreamingCreate(MemorySegment settings, Arena arena) {
        return outputHandle(surfaceStreamingCreate, "surface_streaming_create", arena, settings);
    }

    public void surfaceStreamingDestroy(MemorySegment stream) {
        voidCall(surfaceStreamingDestroy, stream);
    }

    public void surfaceStreamingRegister(MemorySegment stream, MemorySegment settings) {
        check(intCall(surfaceStreamingRegister, stream, settings));
    }

    public void surfaceStreamingUnregister(MemorySegment stream, long id) {
        check(intCall(surfaceStreamingUnregister, stream, id));
    }

    public long surfaceStreamingAddInvoker(MemorySegment stream, MemorySegment invoker, Arena arena) {
        return invokerId(surfaceStreamingAddInvoker, stream, invoker, arena);
    }

    public void surfaceStreamingUpdateInvoker(MemorySegment stream, MemorySegment invoker) {
        check(intCall(surfaceStreamingUpdateInvoker, stream, invoker));
    }

    public void surfaceStreamingRemoveInvoker(MemorySegment stream, long id) {
        check(intCall(surfaceStreamingRemoveInvoker, stream, id));
    }

    public void surfaceStreamingUpdate(MemorySegment stream) {
        NativeCallbackOwner.invokeChecked(() -> {
            check(intCall(surfaceStreamingUpdate, stream));
            return null;
        });
    }

    public void surfaceStreamingClear(MemorySegment stream) {
        check(intCall(surfaceStreamingClear, stream));
    }

    public void surfaceStreamingRebuild(MemorySegment stream, long id, MemorySegment triangles, long count) {
        check(intCall(surfaceStreamingRebuild, stream, id, triangles, count));
    }

    public MemorySegment surfaceStreamingFindPath(MemorySegment stream, MemorySegment query, Arena arena) {
        return NativeCallbackOwner.invoke(
                () -> outputHandle(surfaceStreamingFindPath, "surface_streaming_find_path", arena, stream, query));
    }

    public void surfaceStreamingProject(MemorySegment stream, MemorySegment point, MemorySegment output) {
        check(intCall(surfaceStreamingProject, stream, point, output));
    }

    public MemorySegment surfaceStreamingTile(MemorySegment stream, long id, Arena arena) {
        return outputHandle(surfaceStreamingTile, "surface_streaming_tile", arena, stream, id);
    }

    public void surfaceStreamingStats(MemorySegment stream, MemorySegment output) {
        check(intCall(surfaceStreamingStats, stream, output));
    }

    public void surfaceLoadComplete(MemorySegment request, MemorySegment triangles, long count) {
        check(intCall(surfaceLoadComplete, request, triangles, count));
    }

    private static final int REQUIRED_ABI_MAJOR = 1;
    private final MethodHandle chunkCreate,
            chunkDestroy,
            chunkLoadComplete,
            streamingCreate,
            streamingDestroy,
            streamingRegisterChunk,
            streamingUnregisterChunk,
            streamingAddInvoker,
            streamingUpdateInvoker,
            streamingRemoveInvoker,
            streamingUpdate,
            streamingClear,
            streamingGetStats,
            streamingLoadedChunks,
            streamingCaptureSnapshot;
    private final MethodHandle chunkRead,
            chunkWrite,
            chunkGetInfo,
            chunkGetVolume,
            chunkAddVolume,
            chunkClearVolumes,
            chunkSetBoundaries,
            chunkGetBoundary,
            chunkReplaceOccupied,
            worldArchiveCreate,
            worldArchiveDestroy,
            worldArchiveRead,
            worldArchiveWrite,
            worldArchiveAddChunk,
            worldArchivePrepare,
            worldArchiveAddDelta,
            worldArchiveApplyDeltas,
            worldArchiveInstall,
            worldArchiveClear,
            worldArchiveGetInfo,
            worldArchiveGetChunk,
            worldArchiveGetDelta;
    private final MethodHandle streamingRoute,
            connectivityCreate,
            connectivityDestroy,
            connectivityRebuild,
            connectivityClear,
            connectivityGetInfo,
            connectivityCopyNodes,
            connectivityCopyPortals,
            connectivityRouteNodes,
            connectivityRoutePoints,
            coarseRouteDestroy,
            coarseRouteGetInfo,
            coarseRouteCopyNodes,
            coarseRouteCopyPortals;
    private final MethodHandle pathCreateData, pathCaptureData, pathDataDestroy;
    private static final int REQUIRED_ABI_MINOR = 120;

    private final MethodHandle plannerBuiltin,
            plannerCreate,
            plannerDestroy,
            plannerFindPath,
            plannerGetAlgorithm,
            plannerCopyName,
            plannerRegistryCreate,
            plannerRegistryDestroy,
            plannerRegistryRegister,
            plannerRegistryUnregister,
            plannerRegistryResolve,
            plannerRegistryContains,
            plannerRegistryGetCount,
            plannerRegistryClear;
    private final MethodHandle pipelineCreate, pipelineDestroy, pipelineFindPath;
    private final MethodHandle eventsCreate,
            eventsDestroy,
            eventsDrain,
            eventsGetStats,
            plannerRegistryCreateWithEvents;
    private final MethodHandle pathWriteResult;
    private final MethodHandle queryObserverCreate, queryObserverDestroy;
    private final MethodHandle providerCreate, providerDestroy, providerFindPath, engineAddProvider;
    private final Path library;
    private final MethodHandle motionModelCopyName;
    private final MethodHandle motionModelGroundVehicle;
    private final MethodHandle motionModelSixDof;
    private final MethodHandle motionModelCustom;
    private final MethodHandle motionModelDestroy;
    private final MethodHandle motionModelStep;
    private final MethodHandle drivenStep;
    private final MethodHandle drivenSchedule;
    private final MethodHandle drivenReservedStep;
    private final MethodHandle engineModelRecoverReservations;
    private final MethodHandle engineModelReplanReservations;
    private final MethodHandle engineModelNavigateReservations;
    private final MethodHandle engineModelNavigateFormation;
    private final MethodHandle engineModelReconsiderReservations;
    private final MethodHandle engineDrivenStep;
    private final MethodHandle engineDrivenSchedule;
    private final MethodHandle actionTrajectoryCreate, actionTrajectoryDestroy, actionTrajectorySample;
    private final MethodHandle engineCapturePlayback;
    private final MethodHandle reservationsPublishPrepared;
    private final MethodHandle reservationsPreviewCatalog,
            reservationsPublishCatalog,
            engineReplanCatalog,
            engineNavigateCatalog;

    private final MethodHandle reservationsPreviewCbs;
    private final MethodHandle playbackDestroy;
    private final MethodHandle playbackUpdate;
    private final MethodHandle playbackStatus;
    private final MethodHandle playbackCaptureAction;
    private final MethodHandle playbackCompleteAction;
    private final MethodHandle playbackMotionPlan;
    private final MethodHandle actionTrajectoryReservedStep;
    private final MethodHandle actionTrajectoryCustom, actionTrajectoryAdvance, actionTrajectorySchedule;
    private final MethodHandle drivenRecover;
    private final MethodHandle motionModelDrive;
    private final MethodHandle motionModelRegistryCreate;
    private final MethodHandle motionModelRegistryDestroy;
    private final MethodHandle motionModelRegistryRegister;
    private final MethodHandle motionModelRegistryUnregister;
    private final MethodHandle motionModelRegistryResolve;
    private final MethodHandle motionModelRegistryCopyIds;
    private final MethodHandle motionModelRegistryClear;
    private final MethodHandle smoothingStrategyCreate, smoothingStrategyDestroy;
    private final MethodHandle trajectoryCreateCustom, movementSetTrajectoryCustom;
    private final MethodHandle queryPolicyCreate;
    private final MethodHandle queryPolicyDestroy;
    private final MethodHandle queryCapabilities;
    private final MethodHandle engineQueryCapabilities;
    private final MethodHandle volumeInspect;
    private final MethodHandle groundInspect;
    private final MethodHandle engineInspect;
    private final MethodHandle inspectionDestroy;
    private final MethodHandle inspectionGetInfo;
    private final MethodHandle inspectionGetPrimitive;
    private final MethodHandle apiVersion;
    private final MethodHandle getVersion;
    private final MethodHandle getLastError;
    private final MethodHandle volumeCreate;
    private final MethodHandle volumeDestroy;
    private final MethodHandle volumeId;
    private final MethodHandle volumeSetOccupied;
    private final MethodHandle pathFind;
    private final MethodHandle pathDestroy;
    private final MethodHandle pathGetCount;
    private final MethodHandle pathGetPoint;
    private final MethodHandle pathGetInfo;
    private final MethodHandle worldCreate;
    private final MethodHandle worldDestroy;
    private final MethodHandle worldAddVolume;
    private final MethodHandle worldRemoveVolume;
    private final MethodHandle worldCaptureSnapshot;
    private final MethodHandle snapshotDestroy;
    private final MethodHandle snapshotGetInfo;
    private final MethodHandle snapshotFindPath;
    private final MethodHandle schedulerCreate;
    private final MethodHandle schedulerDestroy;
    private final MethodHandle schedulerGetStats;
    private final MethodHandle schedulerSubmit;
    private final MethodHandle queryDestroy;
    private final MethodHandle queryId;
    private final MethodHandle queryState;
    private final MethodHandle queryCancel;
    private final MethodHandle queryWait;
    private final MethodHandle queryGetResult;
    private final MethodHandle trajectoryCreate;
    private final MethodHandle orcaCreate;
    private final MethodHandle contextSteeringCreate;
    private final MethodHandle avoidanceDestroy;
    private final MethodHandle orcaAddAgent;
    private final MethodHandle contextSteeringAddAgent;
    private final MethodHandle contextSteeringAddObstacle;
    private final MethodHandle avoidanceRemoveAgent;
    private final MethodHandle avoidanceGetAgentCount;
    private final MethodHandle avoidanceSetPosition;
    private final MethodHandle avoidanceSetPreferredVelocity;
    private final MethodHandle contextSteeringSetVelocity;
    private final MethodHandle avoidanceSetShape;
    private final MethodHandle avoidanceGetAgentState;
    private final MethodHandle avoidanceStep;
    private final MethodHandle contextSteeringSetPair;
    private final MethodHandle contextSteeringClearPair;
    private final MethodHandle avoidanceSetIntent;
    private final MethodHandle steeringEvaluate;
    private final MethodHandle trajectoryCreateConfigured;
    private final MethodHandle movementSetTrajectoryConfigured;
    private final MethodHandle trajectoryDestroy;
    private final MethodHandle trajectoryGetInfo;
    private final MethodHandle trajectorySample;
    private final MethodHandle movementSetMotionPlan;

    public void movementSetMotionPlan(MemorySegment controller, MemorySegment plan) {
        check(intCall(movementSetMotionPlan, controller, plan));
    }

    private final MethodHandle movementSnapshot;

    public MemorySegment movementSnapshot(MemorySegment controller, Arena arena) {
        return outputHandle(movementSnapshot, "controller snapshot", arena, controller);
    }

    private final MethodHandle movementCreate;
    private final MethodHandle movementDestroy;
    private final MethodHandle movementSetPath;
    private final MethodHandle movementSetTrajectory;
    private final MethodHandle movementUpdate;
    private final MethodHandle movementClear;
    private final MethodHandle movementSetBraking;
    private final MethodHandle movementGetBraking;

    public boolean movementGetBraking(MemorySegment controller) {
        try (var arena = Arena.ofConfined()) {
            var result = arena.allocate(JAVA_INT);
            check(intCall(movementGetBraking, controller, result));
            return result.get(JAVA_INT, 0) != 0;
        }
    }

    public void movementSetBraking(MemorySegment controller, boolean braking) {
        check(intCall(movementSetBraking, controller, braking ? 1 : 0));
    }

    private final MethodHandle volumeReplaceOccupied;
    private final MethodHandle groundCreate;
    private final MethodHandle groundDestroy;
    private final MethodHandle groundGetInfo;
    private final MethodHandle groundFindPath;
    private final MethodHandle groundCaptureDebug;
    private final MethodHandle groundDebugDestroy;
    private final MethodHandle groundDebugGetInfo;
    private final MethodHandle groundDebugGetTile;
    private final MethodHandle groundDebugGetPolygon;
    private final MethodHandle groundDebugGetLink;
    private final MethodHandle engineCreate;
    private final MethodHandle engineDestroy;
    private final MethodHandle engineAddVolume;
    private final MethodHandle engineBuildSurface;
    private final MethodHandle engineBuildGround;
    private final MethodHandle engineRemoveRegion;
    private final MethodHandle engineAgentCreate;
    private final MethodHandle engineAgentDestroy;
    private final MethodHandle engineNavigate;
    private final MethodHandle engineCancel;
    private final MethodHandle engineUpdate;
    private final MethodHandle engineUpdateAction;
    private final MethodHandle reservationsComparePrepared;
    private final MethodHandle engineTrafficPlayback;
    private final MethodHandle engineFormationPlayback;
    private final MethodHandle engineReplanPlayback;
    private final MethodHandle engineRecoverPlayback;
    private final MethodHandle playbackSchedule;
    private final MethodHandle domainRoutesCreate;
    private final MethodHandle domainRoutesDestroy;
    private final MethodHandle domainRoutesClear;
    private final MethodHandle providerRoutesCopy;
    private final MethodHandle flowCopyPositions;

    public void providerRoutesCopy(MemorySegment a0, MemorySegment a1) {
        check(intCall(providerRoutesCopy, a0, a1));
    }

    public void flowCopyPositions(MemorySegment a0, long a1, long a2, MemorySegment a3) {
        check(intCall(flowCopyPositions, a0, a1, a2, a3));
    }

    private final MethodHandle providerRoutesSource;

    public void providerRoutesSource(MemorySegment routes, MemorySegment provider) {
        check(intCall(providerRoutesSource, routes, provider));
    }

    private final MethodHandle providerRoutesCreate;
    private final MethodHandle providerRoutesDestroy;
    private final MethodHandle providerRoutesFind;
    private final MethodHandle providerRoutesField;
    private final MethodHandle providerRoutesInfo;
    private final MethodHandle providerRoutesClear;
    private final MethodHandle domainRoutesProviderInfo;

    public void providerRoutesCreate(MemorySegment a0, MemorySegment a1, int a2, MemorySegment a3) {
        check(intCall(providerRoutesCreate, a0, a1, a2, a3));
    }

    public void providerRoutesDestroy(MemorySegment a0) {
        voidCall(providerRoutesDestroy, a0);
    }

    public void providerRoutesFind(MemorySegment a0, MemorySegment a1, MemorySegment a2) {
        check(intCall(providerRoutesFind, a0, a1, a2));
    }

    public void providerRoutesField(MemorySegment a0, MemorySegment a1, MemorySegment a2) {
        check(intCall(providerRoutesField, a0, a1, a2));
    }

    public void providerRoutesInfo(MemorySegment a0, MemorySegment a1) {
        check(intCall(providerRoutesInfo, a0, a1));
    }

    public void providerRoutesClear(MemorySegment a0) {
        check(intCall(providerRoutesClear, a0));
    }

    public void domainRoutesProviderInfo(MemorySegment a0, long a1, MemorySegment a2) {
        check(intCall(domainRoutesProviderInfo, a0, a1, a2));
    }

    private final MethodHandle domainRoutesInfo;
    private final MethodHandle engineSetDomainRoutes;

    private final MethodHandle engineGetStatus;
    private final MethodHandle engineGetRoute;
    private final MethodHandle engineCaptureGroundDebug;
    private final MethodHandle engineGetGroundInfo;
    private final MethodHandle engineNavigateQuery;
    private final MethodHandle engineBuildVolume;
    private final MethodHandle engineConnectRegions;
    private final MethodHandle engineConnectGuidedRegions;
    private final MethodHandle engineBuildGroundLod;
    private final MethodHandle engineBuildGroundStream;
    private final MethodHandle engineSynchronizeGroundStream;
    private final MethodHandle engineGetGroundStreamState;
    private final MethodHandle movementGetProgress;
    private final MethodHandle engineNavigateAsync;
    private final MethodHandle engineNavigateThrough;
    private final MethodHandle engineAppendDestination;
    private final MethodHandle engineRequestDestroy;
    private final MethodHandle engineRequestId;
    private final MethodHandle engineRequestState;
    private final MethodHandle engineRequestCancel;
    private final MethodHandle engineRequestWait;
    private final MethodHandle engineRequestGetResult;
    private final MethodHandle engineNotifyChanged;
    private final MethodHandle engineGetRuntimeStats;
    private final MethodHandle engineObserveTemporaryObstacle;
    private final MethodHandle engineRemoveTemporaryObstacle;
    private final MethodHandle engineGetMotionPlan;
    private final MethodHandle motionPlanDestroy;
    private final MethodHandle motionPlanGetInfo;
    private final MethodHandle motionPlanSample;
    private final MethodHandle motionPlanGetPath;
    private final MethodHandle motionPlanGetDiagnostics;
    private final MethodHandle motionPlanGetSegmentCount;
    private final MethodHandle motionPlanGetSegment;
    private final MethodHandle motionPlanGetDeparture;
    private final MethodHandle motionPlanGetDepartureGuidePoint;
    private final MethodHandle pathGetCorridorCount;
    private final MethodHandle pathCaptureCorridor;
    private final MethodHandle corridorDestroy;
    private final MethodHandle corridorGetInfo;
    private final MethodHandle corridorCopyVertices;
    private final MethodHandle corridorCopyTriangles;
    private final MethodHandle corridorCopyCells;
    private final MethodHandle engineRegisterExternalAction;
    private final MethodHandle engineUnregisterExternalAction;
    private final MethodHandle engineCapturePendingAction;
    private final MethodHandle actionDestroy;
    private final MethodHandle actionGetInfo;
    private final MethodHandle actionCopyGuidePoints;
    private final MethodHandle engineCompleteAction;

    public NativeFunctions(Path library) {
        this.library = library;
        Linker linker = Linker.nativeLinker();
        SymbolLookup symbols = SymbolLookup.loaderLookup();

        MethodHandle getApi = bind(linker, symbols, "bts_native_get_api", ofInt(JAVA_INT, ADDRESS));
        MemorySegment dispatch = NativeStructures.structure(Arena.global(), NativeAbi.Size.NATIVE_API);
        int dispatchStatus = intCall(getApi, REQUIRED_ABI_MAJOR, dispatch);
        if (dispatchStatus != NativeStatus.SUCCESS.nativeValue()) {
            throw new IllegalStateException("native library rejected ABI major " + REQUIRED_ABI_MAJOR + " with status "
                    + NativeStatus.fromNative(dispatchStatus));
        }
        if (dispatch.get(JAVA_INT, NativeAbi.Api.ABI_MAJOR) != REQUIRED_ABI_MAJOR
                || dispatch.get(JAVA_INT, NativeAbi.Api.ABI_MINOR) < REQUIRED_ABI_MINOR) {
            throw new IllegalStateException("native dispatch table is older than required ABI " + REQUIRED_ABI_MAJOR
                    + "." + REQUIRED_ABI_MINOR);
        }

        apiVersion = bind(linker, dispatch, NativeAbi.Api.API_VERSION, ofInt());
        pathGetCorridorCount = bind(linker, dispatch, NativeAbi.Api.PATH_GET_CORRIDOR_COUNT, ofInt(ADDRESS, ADDRESS));
        pathCaptureCorridor =
                bind(linker, dispatch, NativeAbi.Api.PATH_CAPTURE_CORRIDOR, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        corridorDestroy = bind(linker, dispatch, NativeAbi.Api.CORRIDOR_DESTROY, ofVoid(ADDRESS));
        corridorGetInfo = bind(linker, dispatch, NativeAbi.Api.CORRIDOR_GET_INFO, ofInt(ADDRESS, ADDRESS));
        corridorCopyVertices = bind(
                linker, dispatch, NativeAbi.Api.CORRIDOR_COPY_VERTICES, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        corridorCopyTriangles = bind(
                linker, dispatch, NativeAbi.Api.CORRIDOR_COPY_TRIANGLES, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        engineRegisterExternalAction = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_REGISTER_EXTERNAL_ACTION,
                ofInt(ADDRESS, JAVA_INT, JAVA_LONG, ADDRESS));
        engineUnregisterExternalAction = bind(
                linker, dispatch, NativeAbi.Api.ENGINE_UNREGISTER_EXTERNAL_ACTION, ofInt(ADDRESS, JAVA_INT, JAVA_LONG));
        engineCapturePendingAction =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_CAPTURE_PENDING_ACTION, ofInt(ADDRESS, ADDRESS, ADDRESS));
        actionDestroy = bind(linker, dispatch, NativeAbi.Api.ACTION_DESTROY, FunctionDescriptor.ofVoid(ADDRESS));
        actionGetInfo = bind(linker, dispatch, NativeAbi.Api.ACTION_GET_INFO, ofInt(ADDRESS, ADDRESS, ADDRESS));
        actionCopyGuidePoints = bind(
                linker,
                dispatch,
                NativeAbi.Api.ACTION_COPY_GUIDE_POINTS,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        engineCompleteAction = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_COMPLETE_ACTION,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_INT));
        corridorCopyCells = bind(
                linker, dispatch, NativeAbi.Api.CORRIDOR_COPY_CELLS, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        engineGetMotionPlan =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_GET_MOTION_PLAN, ofInt(ADDRESS, ADDRESS, ADDRESS));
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
        getVersion = bind(linker, dispatch, NativeAbi.Api.GET_VERSION, ofInt(ADDRESS));
        getLastError = bind(linker, dispatch, NativeAbi.Api.GET_LAST_ERROR, ofInt(ADDRESS));
        volumeCreate = bind(linker, dispatch, NativeAbi.Api.VOLUME_CREATE, ofInt(ADDRESS, ADDRESS));
        volumeDestroy = bind(linker, dispatch, NativeAbi.Api.VOLUME_DESTROY, ofVoid(ADDRESS));
        volumeId = bind(linker, dispatch, NativeAbi.Api.VOLUME_ID, ofLong(ADDRESS));
        volumeSetOccupied = bind(
                linker,
                dispatch,
                NativeAbi.Api.VOLUME_SET_OCCUPIED,
                ofInt(ADDRESS, JAVA_INT, JAVA_INT, JAVA_INT, JAVA_INT));
        pathFind = bind(linker, dispatch, NativeAbi.Api.PATH_FIND, ofInt(ADDRESS, ADDRESS, ADDRESS));
        pathDestroy = bind(linker, dispatch, NativeAbi.Api.PATH_DESTROY, ofVoid(ADDRESS));
        pathGetCount = bind(linker, dispatch, NativeAbi.Api.PATH_GET_COUNT, ofInt(ADDRESS, ADDRESS));
        pathGetPoint = bind(linker, dispatch, NativeAbi.Api.PATH_GET_POINT, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        pathGetInfo = bind(linker, dispatch, NativeAbi.Api.PATH_GET_INFO, ofInt(ADDRESS, ADDRESS));
        worldCreate = bind(linker, dispatch, NativeAbi.Api.WORLD_CREATE, ofInt(ADDRESS, ADDRESS));
        worldDestroy = bind(linker, dispatch, NativeAbi.Api.WORLD_DESTROY, ofVoid(ADDRESS));
        worldAddVolume = bind(linker, dispatch, NativeAbi.Api.WORLD_ADD_VOLUME, ofInt(ADDRESS, ADDRESS));
        worldRemoveVolume = bind(linker, dispatch, NativeAbi.Api.WORLD_REMOVE_VOLUME, ofInt(ADDRESS, JAVA_LONG));
        worldCaptureSnapshot = bind(linker, dispatch, NativeAbi.Api.WORLD_CAPTURE_SNAPSHOT, ofInt(ADDRESS, ADDRESS));
        snapshotDestroy = bind(linker, dispatch, NativeAbi.Api.SNAPSHOT_DESTROY, ofVoid(ADDRESS));
        snapshotGetInfo = bind(linker, dispatch, NativeAbi.Api.SNAPSHOT_GET_INFO, ofInt(ADDRESS, ADDRESS));
        snapshotFindPath = bind(linker, dispatch, NativeAbi.Api.SNAPSHOT_FIND_PATH, ofInt(ADDRESS, ADDRESS, ADDRESS));
        schedulerCreate = bind(linker, dispatch, NativeAbi.Api.SCHEDULER_CREATE, ofInt(ADDRESS, ADDRESS));
        schedulerDestroy = bind(linker, dispatch, NativeAbi.Api.SCHEDULER_DESTROY, ofVoid(ADDRESS));
        schedulerSubmit =
                bind(linker, dispatch, NativeAbi.Api.SCHEDULER_SUBMIT, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        schedulerGetStats = bind(linker, dispatch, NativeAbi.Api.SCHEDULER_GET_STATS, ofInt(ADDRESS, ADDRESS));
        queryDestroy = bind(linker, dispatch, NativeAbi.Api.QUERY_DESTROY, ofVoid(ADDRESS));
        queryId = bind(linker, dispatch, NativeAbi.Api.QUERY_ID, ofLong(ADDRESS));
        queryState = bind(linker, dispatch, NativeAbi.Api.QUERY_STATE, ofInt(ADDRESS));
        queryCancel = bind(linker, dispatch, NativeAbi.Api.QUERY_CANCEL, ofInt(ADDRESS));
        queryWait = bind(linker, dispatch, NativeAbi.Api.QUERY_WAIT, ofInt(ADDRESS, JAVA_LONG));
        queryGetResult = bind(linker, dispatch, NativeAbi.Api.QUERY_GET_RESULT, ofInt(ADDRESS, ADDRESS));
        orcaCreate = bind(linker, dispatch, NativeAbi.Api.ORCA_CREATE, ofInt(ADDRESS, ADDRESS));
        contextSteeringCreate = bind(linker, dispatch, NativeAbi.Api.CONTEXT_STEERING_CREATE, ofInt(ADDRESS, ADDRESS));
        avoidanceDestroy = bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_DESTROY, ofVoid(ADDRESS));
        orcaAddAgent = bind(linker, dispatch, NativeAbi.Api.ORCA_ADD_AGENT, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        contextSteeringAddAgent = bind(
                linker, dispatch, NativeAbi.Api.CONTEXT_STEERING_ADD_AGENT, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        contextSteeringAddObstacle = bind(
                linker,
                dispatch,
                NativeAbi.Api.CONTEXT_STEERING_ADD_OBSTACLE,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        avoidanceRemoveAgent = bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_REMOVE_AGENT, ofInt(ADDRESS, JAVA_LONG));
        avoidanceGetAgentCount =
                bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_GET_AGENT_COUNT, ofInt(ADDRESS, ADDRESS));
        avoidanceSetPosition =
                bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_SET_POSITION, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        avoidanceSetPreferredVelocity = bind(
                linker, dispatch, NativeAbi.Api.AVOIDANCE_SET_PREFERRED_VELOCITY, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        contextSteeringSetVelocity =
                bind(linker, dispatch, NativeAbi.Api.CONTEXT_STEERING_SET_VELOCITY, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        avoidanceSetShape =
                bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_SET_SHAPE, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        avoidanceGetAgentState =
                bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_GET_AGENT_STATE, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        avoidanceStep = bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_STEP, ofInt(ADDRESS, ADDRESS, JAVA_FLOAT));
        contextSteeringSetPair = bind(
                linker,
                dispatch,
                NativeAbi.Api.CONTEXT_STEERING_SET_PAIR,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        contextSteeringClearPair =
                bind(linker, dispatch, NativeAbi.Api.CONTEXT_STEERING_CLEAR_PAIR, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG));
        avoidanceSetIntent =
                bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_SET_INTENT, ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        steeringEvaluate = bind(linker, dispatch, NativeAbi.Api.STEERING_EVALUATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        trajectoryCreateConfigured = bind(
                linker,
                dispatch,
                NativeAbi.Api.TRAJECTORY_CREATE_CONFIGURED,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        movementSetTrajectoryConfigured = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOVEMENT_SET_TRAJECTORY_CONFIGURED,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        trajectoryCreate =
                bind(linker, dispatch, NativeAbi.Api.TRAJECTORY_CREATE, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        trajectoryDestroy = bind(linker, dispatch, NativeAbi.Api.TRAJECTORY_DESTROY, ofVoid(ADDRESS));
        trajectoryGetInfo = bind(linker, dispatch, NativeAbi.Api.TRAJECTORY_GET_INFO, ofInt(ADDRESS, ADDRESS));
        trajectorySample = bind(linker, dispatch, NativeAbi.Api.TRAJECTORY_SAMPLE, ofInt(ADDRESS, JAVA_FLOAT, ADDRESS));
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
        volumeReplaceOccupied = bind(
                linker,
                dispatch,
                NativeAbi.Api.VOLUME_REPLACE_OCCUPIED,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        groundCreate = bind(
                linker, dispatch, NativeAbi.Api.GROUND_CREATE, ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS));
        groundDestroy = bind(linker, dispatch, NativeAbi.Api.GROUND_DESTROY, ofVoid(ADDRESS));
        groundGetInfo = bind(linker, dispatch, NativeAbi.Api.GROUND_GET_INFO, ofInt(ADDRESS, ADDRESS));
        groundFindPath = bind(linker, dispatch, NativeAbi.Api.GROUND_FIND_PATH, ofInt(ADDRESS, ADDRESS, ADDRESS));
        plannerBuiltin = bind(linker, dispatch, NativeAbi.Api.PLANNER_BUILTIN, ofInt(JAVA_INT, ADDRESS));
        plannerCreate = bind(linker, dispatch, NativeAbi.Api.PLANNER_CREATE, ofInt(ADDRESS, ADDRESS));
        plannerDestroy = bind(linker, dispatch, NativeAbi.Api.PLANNER_DESTROY, ofVoid(ADDRESS));
        plannerFindPath =
                bind(linker, dispatch, NativeAbi.Api.PLANNER_FIND_PATH, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        plannerGetAlgorithm = bind(linker, dispatch, NativeAbi.Api.PLANNER_GET_ALGORITHM, ofInt(ADDRESS, ADDRESS));
        plannerCopyName =
                bind(linker, dispatch, NativeAbi.Api.PLANNER_COPY_NAME, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        plannerRegistryCreate = bind(linker, dispatch, NativeAbi.Api.PLANNER_REGISTRY_CREATE, ofInt(ADDRESS));
        plannerRegistryDestroy = bind(linker, dispatch, NativeAbi.Api.PLANNER_REGISTRY_DESTROY, ofVoid(ADDRESS));
        plannerRegistryRegister =
                bind(linker, dispatch, NativeAbi.Api.PLANNER_REGISTRY_REGISTER, ofInt(ADDRESS, ADDRESS, ADDRESS));
        plannerRegistryUnregister =
                bind(linker, dispatch, NativeAbi.Api.PLANNER_REGISTRY_UNREGISTER, ofInt(ADDRESS, JAVA_LONG));
        plannerRegistryResolve =
                bind(linker, dispatch, NativeAbi.Api.PLANNER_REGISTRY_RESOLVE, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        plannerRegistryContains =
                bind(linker, dispatch, NativeAbi.Api.PLANNER_REGISTRY_CONTAINS, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        plannerRegistryGetCount =
                bind(linker, dispatch, NativeAbi.Api.PLANNER_REGISTRY_GET_COUNT, ofInt(ADDRESS, ADDRESS));
        plannerRegistryClear = bind(linker, dispatch, NativeAbi.Api.PLANNER_REGISTRY_CLEAR, ofInt(ADDRESS));
        queryObserverCreate = bind(linker, dispatch, NativeAbi.Api.QUERY_OBSERVER_CREATE, ofInt(ADDRESS, ADDRESS));
        queryObserverDestroy = bind(linker, dispatch, NativeAbi.Api.QUERY_OBSERVER_DESTROY, ofVoid(ADDRESS));
        pipelineCreate = bind(linker, dispatch, NativeAbi.Api.PIPELINE_CREATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        pipelineDestroy = bind(linker, dispatch, NativeAbi.Api.PIPELINE_DESTROY, ofVoid(ADDRESS));
        pipelineFindPath = bind(
                linker, dispatch, NativeAbi.Api.PIPELINE_FIND_PATH, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        eventsCreate = bind(linker, dispatch, NativeAbi.Api.EVENTS_CREATE, ofInt(JAVA_LONG, ADDRESS));
        eventsDestroy = bind(linker, dispatch, NativeAbi.Api.EVENTS_DESTROY, ofVoid(ADDRESS));
        eventsDrain = bind(linker, dispatch, NativeAbi.Api.EVENTS_DRAIN, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        eventsGetStats = bind(linker, dispatch, NativeAbi.Api.EVENTS_GET_STATS, ofInt(ADDRESS, ADDRESS));
        plannerRegistryCreateWithEvents =
                bind(linker, dispatch, NativeAbi.Api.PLANNER_REGISTRY_CREATE_WITH_EVENTS, ofInt(ADDRESS, ADDRESS));
        chunkCreate = bind(linker, dispatch, NativeAbi.Api.CHUNK_CREATE, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        chunkDestroy = bind(linker, dispatch, NativeAbi.Api.CHUNK_DESTROY, ofVoid(ADDRESS));
        chunkLoadComplete = bind(linker, dispatch, NativeAbi.Api.CHUNK_LOAD_COMPLETE, ofInt(ADDRESS, ADDRESS));
        streamingCreate = bind(linker, dispatch, NativeAbi.Api.STREAMING_CREATE, ofInt(ADDRESS, ADDRESS));
        constraintCallbacks = bind(linker, dispatch, NativeAbi.Api.CONSTRAINT_CALLBACKS, ofInt(ADDRESS, ADDRESS));
        volumeSpatialQueries = bind(linker, dispatch, NativeAbi.Api.VOLUME_SPATIAL_QUERIES, ofInt(ADDRESS, ADDRESS));
        providerSpatialQueries =
                bind(linker, dispatch, NativeAbi.Api.PROVIDER_SPATIAL_QUERIES, ofInt(ADDRESS, ADDRESS));
        spatialDestroy = bind(linker, dispatch, NativeAbi.Api.SPATIAL_DESTROY, ofVoid(ADDRESS));
        spatialNavigable =
                bind(linker, dispatch, NativeAbi.Api.SPATIAL_NAVIGABLE, ofInt(ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        spatialNavigableBatch = bind(
                linker,
                dispatch,
                NativeAbi.Api.SPATIAL_NAVIGABLE_BATCH,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, JAVA_FLOAT, ADDRESS));
        spatialProject =
                bind(linker, dispatch, NativeAbi.Api.SPATIAL_PROJECT, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        spatialProjectBatch = bind(
                linker,
                dispatch,
                NativeAbi.Api.SPATIAL_PROJECT_BATCH,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        spatialRandom = bind(
                linker,
                dispatch,
                NativeAbi.Api.SPATIAL_RANDOM,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS));
        spatialTrace = bind(linker, dispatch, NativeAbi.Api.SPATIAL_TRACE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        spatialTraceMany =
                bind(linker, dispatch, NativeAbi.Api.SPATIAL_TRACE_MANY, ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        raycastDestroy = bind(linker, dispatch, NativeAbi.Api.RAYCAST_DESTROY, ofVoid(ADDRESS));
        raycastInfo = bind(linker, dispatch, NativeAbi.Api.RAYCAST_INFO, ofInt(ADDRESS, ADDRESS));
        raycastTraversal = bind(
                linker,
                dispatch,
                NativeAbi.Api.RAYCAST_TRAVERSAL,
                ofInt(ADDRESS, JAVA_INT, JAVA_LONG, JAVA_LONG, ADDRESS));
        spatialCone = bind(linker, dispatch, NativeAbi.Api.SPATIAL_CONE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        spatialConeMany =
                bind(linker, dispatch, NativeAbi.Api.SPATIAL_CONE_MANY, ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        coneDestroy = bind(linker, dispatch, NativeAbi.Api.CONE_DESTROY, ofVoid(ADDRESS));
        coneInfo = bind(linker, dispatch, NativeAbi.Api.CONE_INFO, ofInt(ADDRESS, ADDRESS));
        coneVoxels = bind(linker, dispatch, NativeAbi.Api.CONE_VOXELS, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        spatialPathLength = bind(linker, dispatch, NativeAbi.Api.SPATIAL_PATH_LENGTH, ofInt(ADDRESS, ADDRESS, ADDRESS));
        spatialPathLengths = bind(
                linker,
                dispatch,
                NativeAbi.Api.SPATIAL_PATH_LENGTHS,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        spatialRandomReachable = bind(
                linker,
                dispatch,
                NativeAbi.Api.SPATIAL_RANDOM_REACHABLE,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS));
        pathSample = bind(linker, dispatch, NativeAbi.Api.PATH_SAMPLE, ofInt(ADDRESS, JAVA_FLOAT, JAVA_LONG, ADDRESS));
        pathSamplesDestroy = bind(linker, dispatch, NativeAbi.Api.PATH_SAMPLES_DESTROY, ofVoid(ADDRESS));
        pathSamplesCount = bind(linker, dispatch, NativeAbi.Api.PATH_SAMPLES_COUNT, ofInt(ADDRESS, ADDRESS));
        pathSamplesCopy =
                bind(linker, dispatch, NativeAbi.Api.PATH_SAMPLES_COPY, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        tacticalCreate = bind(linker, dispatch, NativeAbi.Api.TACTICAL_CREATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        tacticalDestroy = bind(linker, dispatch, NativeAbi.Api.TACTICAL_DESTROY, ofVoid(ADDRESS));
        tacticalInfo = bind(linker, dispatch, NativeAbi.Api.TACTICAL_INFO, ofInt(ADDRESS, ADDRESS));
        tacticalMessage =
                bind(linker, dispatch, NativeAbi.Api.TACTICAL_MESSAGE, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        tacticalRegion = bind(linker, dispatch, NativeAbi.Api.TACTICAL_REGION, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        tacticalRegionIndices = bind(
                linker,
                dispatch,
                NativeAbi.Api.TACTICAL_REGION_INDICES,
                ofInt(ADDRESS, JAVA_LONG, JAVA_INT, JAVA_LONG, JAVA_LONG, ADDRESS));
        tacticalFindBest = bind(
                linker,
                dispatch,
                NativeAbi.Api.TACTICAL_FIND_BEST,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        trackerCreate = bind(linker, dispatch, NativeAbi.Api.TRACKER_CREATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        trackerDestroy = bind(linker, dispatch, NativeAbi.Api.TRACKER_DESTROY, ofVoid(ADDRESS));
        trackerUpdate = bind(
                linker, dispatch, NativeAbi.Api.TRACKER_UPDATE, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        trackerInfo = bind(linker, dispatch, NativeAbi.Api.TRACKER_INFO, ofInt(ADDRESS, ADDRESS));
        trackerReset = bind(linker, dispatch, NativeAbi.Api.TRACKER_RESET, ofInt(ADDRESS));
        navigatorCreate = bind(
                linker,
                dispatch,
                NativeAbi.Api.NAVIGATOR_CREATE,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        navigatorDestroy = bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_DESTROY, ofVoid(ADDRESS));
        navigatorRequest = bind(
                linker,
                dispatch,
                NativeAbi.Api.NAVIGATOR_REQUEST,
                ofInt(ADDRESS, JAVA_INT, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        navigatorUpdateTarget =
                bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_UPDATE_TARGET, ofInt(ADDRESS, ADDRESS, ADDRESS));
        navigatorAppendDestination =
                bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_APPEND_DESTINATION, ofInt(ADDRESS, ADDRESS, ADDRESS));
        navigatorLookTarget =
                bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_LOOK_TARGET, ofInt(ADDRESS, ADDRESS, ADDRESS));
        navigatorStop = bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_STOP, ofInt(ADDRESS, ADDRESS));
        navigatorCancel = bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_CANCEL, ofInt(ADDRESS, ADDRESS));
        navigatorReset = bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_RESET, ofInt(ADDRESS));
        navigatorUpdate =
                bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_UPDATE, ofInt(ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        navigatorInfo = bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_INFO, ofInt(ADDRESS, ADDRESS));
        navigatorDrainEvents = bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_DRAIN_EVENTS, ofInt(ADDRESS, ADDRESS));
        navigatorEventsDestroy = bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_EVENTS_DESTROY, ofVoid(ADDRESS));
        navigatorEventsCount = bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_EVENTS_COUNT, ofInt(ADDRESS, ADDRESS));
        navigatorEvent = bind(linker, dispatch, NativeAbi.Api.NAVIGATOR_EVENT, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        navigatorEventMessage = bind(
                linker,
                dispatch,
                NativeAbi.Api.NAVIGATOR_EVENT_MESSAGE,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS));
        inspectionCreate =
                bind(linker, dispatch, NativeAbi.Api.INSPECTION_CREATE, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        constraintCreate = bind(linker, dispatch, NativeAbi.Api.CONSTRAINT_CREATE, ofInt(ADDRESS, ADDRESS));
        constraintRetain = bind(linker, dispatch, NativeAbi.Api.CONSTRAINT_RETAIN, ofInt(ADDRESS, ADDRESS));
        spatialEvaluateSegment =
                bind(linker, dispatch, NativeAbi.Api.SPATIAL_EVALUATE_SEGMENT, ofInt(ADDRESS, ADDRESS, ADDRESS));
        spatialValidatePath =
                bind(linker, dispatch, NativeAbi.Api.SPATIAL_VALIDATE_PATH, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        spatialProcessPath =
                bind(linker, dispatch, NativeAbi.Api.SPATIAL_PROCESS_PATH, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        semanticCreate = bind(linker, dispatch, NativeAbi.Api.SEMANTIC_CREATE, ofInt(ADDRESS));
        semanticDestroy = bind(linker, dispatch, NativeAbi.Api.SEMANTIC_DESTROY, ofVoid(ADDRESS));
        semanticPut = bind(linker, dispatch, NativeAbi.Api.SEMANTIC_PUT, ofInt(ADDRESS, ADDRESS, ADDRESS));
        semanticRemove = bind(linker, dispatch, NativeAbi.Api.SEMANTIC_REMOVE, ofInt(ADDRESS, JAVA_LONG));
        semanticClear = bind(linker, dispatch, NativeAbi.Api.SEMANTIC_CLEAR, ofInt(ADDRESS));
        semanticRevision = bind(linker, dispatch, NativeAbi.Api.SEMANTIC_REVISION, ofInt(ADDRESS, ADDRESS));
        semanticSnapshot = bind(linker, dispatch, NativeAbi.Api.SEMANTIC_SNAPSHOT, ofInt(ADDRESS, ADDRESS));
        semanticSnapshotDestroy = bind(linker, dispatch, NativeAbi.Api.SEMANTIC_SNAPSHOT_DESTROY, ofVoid(ADDRESS));
        semanticSnapshotInfo =
                bind(linker, dispatch, NativeAbi.Api.SEMANTIC_SNAPSHOT_INFO, ofInt(ADDRESS, ADDRESS, ADDRESS));
        semanticSnapshotArea =
                bind(linker, dispatch, NativeAbi.Api.SEMANTIC_SNAPSHOT_AREA, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        semanticSnapshotFind =
                bind(linker, dispatch, NativeAbi.Api.SEMANTIC_SNAPSHOT_FIND, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        semanticSnapshotResolve =
                bind(linker, dispatch, NativeAbi.Api.SEMANTIC_SNAPSHOT_RESOLVE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        semanticSnapshotAnnotate = bind(
                linker,
                dispatch,
                NativeAbi.Api.SEMANTIC_SNAPSHOT_ANNOTATE,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        semanticSnapshotPolicy =
                bind(linker, dispatch, NativeAbi.Api.SEMANTIC_SNAPSHOT_POLICY, ofInt(ADDRESS, ADDRESS, ADDRESS));
        volumeRepair =
                bind(linker, dispatch, NativeAbi.Api.VOLUME_REPAIR, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        replanDestroy = bind(linker, dispatch, NativeAbi.Api.REPLAN_DESTROY, ofVoid(ADDRESS));
        replanInfo = bind(linker, dispatch, NativeAbi.Api.REPLAN_INFO, ofInt(ADDRESS, ADDRESS));
        replanPath = bind(linker, dispatch, NativeAbi.Api.REPLAN_PATH, ofInt(ADDRESS, ADDRESS));
        replanMessage =
                bind(linker, dispatch, NativeAbi.Api.REPLAN_MESSAGE, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        providerInfo = bind(linker, dispatch, NativeAbi.Api.PROVIDER_INFO, ofInt(ADDRESS, ADDRESS));
        providerQueryCapabilities =
                bind(linker, dispatch, NativeAbi.Api.PROVIDER_QUERY_CAPABILITIES, ofInt(ADDRESS, ADDRESS));
        providerInspect = bind(linker, dispatch, NativeAbi.Api.PROVIDER_INSPECT, ofInt(ADDRESS, ADDRESS, ADDRESS));
        providerCaptureConstraint =
                bind(linker, dispatch, NativeAbi.Api.PROVIDER_CAPTURE_CONSTRAINT, ofInt(ADDRESS, ADDRESS, ADDRESS));
        constraintDestroy = bind(linker, dispatch, NativeAbi.Api.CONSTRAINT_DESTROY, ofVoid(ADDRESS));
        constraintStamp = bind(linker, dispatch, NativeAbi.Api.CONSTRAINT_STAMP, ofInt(ADDRESS, ADDRESS));
        constraintContains =
                bind(linker, dispatch, NativeAbi.Api.CONSTRAINT_CONTAINS, ofInt(ADDRESS, ADDRESS, ADDRESS));
        constraintPermitsSegment = bind(
                linker,
                dispatch,
                NativeAbi.Api.CONSTRAINT_PERMITS_SEGMENT,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        constraintPreferredRoom = bind(
                linker,
                dispatch,
                NativeAbi.Api.CONSTRAINT_PREFERRED_ROOM,
                ofInt(ADDRESS, ADDRESS, JAVA_FLOAT, JAVA_FLOAT, ADDRESS));
        streamingResidency = bind(linker, dispatch, NativeAbi.Api.STREAMING_RESIDENCY, ofInt(ADDRESS, ADDRESS));
        streamingResidencyHint =
                bind(linker, dispatch, NativeAbi.Api.STREAMING_RESIDENCY_HINT, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        streamingInvokerVelocity =
                bind(linker, dispatch, NativeAbi.Api.STREAMING_INVOKER_VELOCITY, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        surfaceStreamingResidency =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_RESIDENCY, ofInt(ADDRESS, ADDRESS));
        surfaceStreamingResidencyHint = bind(
                linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_RESIDENCY_HINT, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        surfaceStreamingInvokerVelocity = bind(
                linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_INVOKER_VELOCITY, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        formationCreate = bind(linker, dispatch, NativeAbi.Api.FORMATION_CREATE, ofInt(ADDRESS, ADDRESS));
        engineAgentCreateConfigured = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_AGENT_CREATE_CONFIGURED,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        engineSetCongestion = bind(linker, dispatch, NativeAbi.Api.ENGINE_SET_CONGESTION, ofInt(ADDRESS, ADDRESS));
        engineSetReservationExecution = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_SET_RESERVATION_EXECUTION,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_FLOAT, ADDRESS));
        engineRecoverReservations = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_RECOVER_RESERVATIONS,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS));
        engineReplanReservations = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_REPLAN_RESERVATIONS,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS));
        engineNavigateReservations = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_NAVIGATE_RESERVATIONS,
                ofInt(
                        ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG,
                        ADDRESS));
        engineReconsiderReservations = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_RECONSIDER_RESERVATIONS,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));

        movingFormationBuild = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOVING_FORMATION_BUILD,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS));
        movingFormationDestroy =
                bind(linker, dispatch, NativeAbi.Api.MOVING_FORMATION_DESTROY, FunctionDescriptor.ofVoid(ADDRESS));
        movingFormationInfo = bind(linker, dispatch, NativeAbi.Api.MOVING_FORMATION_INFO, ofInt(ADDRESS, ADDRESS));
        movingFormationCopyFrames = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOVING_FORMATION_COPY_FRAMES,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        movingFormationCopyTracks = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOVING_FORMATION_COPY_TRACKS,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        movingFormationCopyPoints = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOVING_FORMATION_COPY_POINTS,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_LONG, ADDRESS));

        formationLayout = bind(
                linker,
                dispatch,
                NativeAbi.Api.FORMATION_LAYOUT,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, JAVA_FLOAT, ADDRESS, ADDRESS, JAVA_LONG));
        engineSetBraking = bind(linker, dispatch, NativeAbi.Api.ENGINE_SET_BRAKING, ofInt(ADDRESS, ADDRESS, JAVA_INT));
        engineSetTraffic = bind(linker, dispatch, NativeAbi.Api.ENGINE_SET_TRAFFIC, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineGetTraffic = bind(linker, dispatch, NativeAbi.Api.ENGINE_GET_TRAFFIC, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineNavigateFormation = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_NAVIGATE_FORMATION,
                ofInt(
                        ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS,
                        ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS));
        engineReservationTrajectory = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_RESERVATION_TRAJECTORY,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        engineReservationExecutionStatus = bind(
                linker, dispatch, NativeAbi.Api.ENGINE_RESERVATION_EXECUTION_STATUS, ofInt(ADDRESS, ADDRESS, ADDRESS));
        congestionCollect = bind(
                linker,
                dispatch,
                NativeAbi.Api.CONGESTION_COLLECT,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_LONG, JAVA_DOUBLE, ADDRESS, JAVA_LONG));
        engineCollectCongestion = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_COLLECT_CONGESTION,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_LONG, JAVA_DOUBLE, JAVA_FLOAT, JAVA_FLOAT));
        formationDestroy = bind(linker, dispatch, NativeAbi.Api.FORMATION_DESTROY, ofVoid(ADDRESS));
        formationFrame = bind(linker, dispatch, NativeAbi.Api.FORMATION_FRAME, ofInt(ADDRESS, ADDRESS));
        formationAdd = bind(linker, dispatch, NativeAbi.Api.FORMATION_ADD, ofInt(ADDRESS, ADDRESS));
        formationSlots = bind(linker, dispatch, NativeAbi.Api.FORMATION_SLOTS, ofInt(ADDRESS, ADDRESS, JAVA_LONG));
        formationCosts = bind(linker, dispatch, NativeAbi.Api.FORMATION_COSTS, ofInt(ADDRESS, ADDRESS, JAVA_LONG));
        formationNext = bind(linker, dispatch, NativeAbi.Api.FORMATION_NEXT, ofInt(ADDRESS));
        formationExecute = bind(linker, dispatch, NativeAbi.Api.FORMATION_EXECUTE, ofInt(ADDRESS, JAVA_DOUBLE));
        formationCancel = bind(linker, dispatch, NativeAbi.Api.FORMATION_CANCEL, ofVoid(ADDRESS));
        formationInfo = bind(linker, dispatch, NativeAbi.Api.FORMATION_INFO, ofInt(ADDRESS, ADDRESS));
        formationCopyAssignments = bind(
                linker,
                dispatch,
                NativeAbi.Api.FORMATION_COPY_ASSIGNMENTS,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        mapfCopySteps = bind(
                linker,
                dispatch,
                NativeAbi.Api.MAPF_COPY_STEPS,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_LONG, ADDRESS));
        mapfCreate = bind(linker, dispatch, NativeAbi.Api.MAPF_CREATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        mapfDestroy = bind(linker, dispatch, NativeAbi.Api.MAPF_DESTROY, ofVoid(ADDRESS));
        mapfAdd = bind(linker, dispatch, NativeAbi.Api.MAPF_ADD, ofInt(ADDRESS, ADDRESS));
        mapfExecute = bind(linker, dispatch, NativeAbi.Api.MAPF_EXECUTE, ofInt(ADDRESS, JAVA_DOUBLE));
        mapfCancel = bind(linker, dispatch, NativeAbi.Api.MAPF_CANCEL, ofVoid(ADDRESS));
        mapfInfo = bind(linker, dispatch, NativeAbi.Api.MAPF_INFO, ofInt(ADDRESS, ADDRESS));
        mapfRouteInfo = bind(linker, dispatch, NativeAbi.Api.MAPF_ROUTE_INFO, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        mapfCopyPoints = bind(
                linker,
                dispatch,
                NativeAbi.Api.MAPF_COPY_POINTS,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_LONG, ADDRESS));
        movingFormationCopyOffsets = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOVING_FORMATION_COPY_OFFSETS,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        computeCapabilities =
                bind(linker, dispatch, NativeAbi.Api.COMPUTE_CAPABILITIES, ofInt(JAVA_INT, JAVA_INT, ADDRESS));
        incrementalCreate = bind(linker, dispatch, NativeAbi.Api.INCREMENTAL_CREATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        incrementalDestroy = bind(linker, dispatch, NativeAbi.Api.INCREMENTAL_DESTROY, ofVoid(ADDRESS));
        incrementalRefresh =
                bind(linker, dispatch, NativeAbi.Api.INCREMENTAL_REFRESH, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        incrementalFind =
                bind(linker, dispatch, NativeAbi.Api.INCREMENTAL_FIND, ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        incrementalFlow = bind(linker, dispatch, NativeAbi.Api.INCREMENTAL_FLOW, ofInt(ADDRESS, ADDRESS));
        incrementalInfo = bind(linker, dispatch, NativeAbi.Api.INCREMENTAL_INFO, ofInt(ADDRESS, ADDRESS));
        flowDestroy = bind(linker, dispatch, NativeAbi.Api.FLOW_DESTROY, ofVoid(ADDRESS));
        flowInfo = bind(linker, dispatch, NativeAbi.Api.FLOW_INFO, ofInt(ADDRESS, ADDRESS));
        flowCopyEntries =
                bind(linker, dispatch, NativeAbi.Api.FLOW_COPY_ENTRIES, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        congestionCreate = bind(linker, dispatch, NativeAbi.Api.CONGESTION_CREATE, ofInt(ADDRESS, ADDRESS));
        congestionDestroy = bind(linker, dispatch, NativeAbi.Api.CONGESTION_DESTROY, ofVoid(ADDRESS));
        congestionAdvance = bind(
                linker,
                dispatch,
                NativeAbi.Api.CONGESTION_ADVANCE,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_LONG, JAVA_DOUBLE));
        congestionObserve = bind(
                linker, dispatch, NativeAbi.Api.CONGESTION_OBSERVE, ofInt(ADDRESS, JAVA_LONG, ADDRESS, JAVA_FLOAT));
        congestionCapture = bind(linker, dispatch, NativeAbi.Api.CONGESTION_CAPTURE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        congestionObservations = bind(
                linker, dispatch, NativeAbi.Api.CONGESTION_OBSERVATIONS, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        reservationsCreate = bind(linker, dispatch, NativeAbi.Api.RESERVATIONS_CREATE, ofInt(ADDRESS, ADDRESS));
        reservationsSample = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_SAMPLE,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_DOUBLE, ADDRESS));
        reservationsCheckStep = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_CHECK_STEP,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_FLOAT, ADDRESS, ADDRESS, ADDRESS));
        reservationsReserveAll = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_RESERVE_ALL,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS));
        reservationsDestroy = bind(linker, dispatch, NativeAbi.Api.RESERVATIONS_DESTROY, ofVoid(ADDRESS));
        reservationsAdvance = bind(
                linker, dispatch, NativeAbi.Api.RESERVATIONS_ADVANCE, ofInt(ADDRESS, JAVA_LONG, JAVA_DOUBLE, ADDRESS));
        reservationsRelease = bind(
                linker, dispatch, NativeAbi.Api.RESERVATIONS_RELEASE, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        reservationsCheck = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_CHECK,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_FLOAT, ADDRESS, JAVA_LONG, ADDRESS));
        reservationsReserve = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_RESERVE,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_FLOAT, ADDRESS, JAVA_LONG, ADDRESS));
        reservationsSchedule = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_SCHEDULE,
                ofInt(
                        ADDRESS,
                        JAVA_LONG,
                        JAVA_LONG,
                        JAVA_FLOAT,
                        ADDRESS,
                        JAVA_LONG,
                        ADDRESS,
                        JAVA_LONG,
                        ADDRESS,
                        ADDRESS,
                        ADDRESS,
                        ADDRESS));
        reservationsInfo = bind(linker, dispatch, NativeAbi.Api.RESERVATIONS_INFO, ofInt(ADDRESS, ADDRESS));
        batchCreate = bind(linker, dispatch, NativeAbi.Api.BATCH_CREATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        batchAdd = bind(linker, dispatch, NativeAbi.Api.BATCH_ADD, ofInt(ADDRESS, ADDRESS));
        batchExecute = bind(linker, dispatch, NativeAbi.Api.BATCH_EXECUTE, ofInt(ADDRESS));
        batchCancel = bind(linker, dispatch, NativeAbi.Api.BATCH_CANCEL, ofVoid(ADDRESS));
        batchCount = bind(linker, dispatch, NativeAbi.Api.BATCH_COUNT, ofInt(ADDRESS, ADDRESS));
        batchResult = bind(linker, dispatch, NativeAbi.Api.BATCH_RESULT, ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        batchDestroy = bind(linker, dispatch, NativeAbi.Api.BATCH_DESTROY, ofVoid(ADDRESS));
        groundCaptureProvider = bind(linker, dispatch, NativeAbi.Api.GROUND_CAPTURE_PROVIDER, ofInt(ADDRESS, ADDRESS));
        providerEstimate = bind(linker, dispatch, NativeAbi.Api.PROVIDER_ESTIMATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        estimateDestroy = bind(linker, dispatch, NativeAbi.Api.ESTIMATE_DESTROY, ofVoid(ADDRESS));
        estimateInfo = bind(linker, dispatch, NativeAbi.Api.ESTIMATE_INFO, ofInt(ADDRESS, ADDRESS));
        estimatePath = bind(linker, dispatch, NativeAbi.Api.ESTIMATE_PATH, ofInt(ADDRESS, ADDRESS));
        estimateMessage =
                bind(linker, dispatch, NativeAbi.Api.ESTIMATE_MESSAGE, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        retainedBudgetCreate = bind(linker, dispatch, NativeAbi.Api.RETAINED_BUDGET_CREATE, ofInt(JAVA_LONG, ADDRESS));
        retainedBudgetDestroy = bind(linker, dispatch, NativeAbi.Api.RETAINED_BUDGET_DESTROY, ofVoid(ADDRESS));
        retainedBudgetInfo = bind(linker, dispatch, NativeAbi.Api.RETAINED_BUDGET_INFO, ofInt(ADDRESS, ADDRESS));
        occlusionCreate = bind(linker, dispatch, NativeAbi.Api.OCCLUSION_CREATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        occlusionDestroy = bind(linker, dispatch, NativeAbi.Api.OCCLUSION_DESTROY, ofVoid(ADDRESS));
        occlusionUpdate = bind(linker, dispatch, NativeAbi.Api.OCCLUSION_UPDATE, ofInt(ADDRESS, ADDRESS, JAVA_LONG));
        occlusionUpdateShape = bind(
                linker, dispatch, NativeAbi.Api.OCCLUSION_UPDATE_SHAPE, ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG));
        occlusionClear = bind(linker, dispatch, NativeAbi.Api.OCCLUSION_CLEAR, ofInt(ADDRESS));
        occlusionInfo = bind(linker, dispatch, NativeAbi.Api.OCCLUSION_INFO, ofInt(ADDRESS, ADDRESS));
        occlusionCopyVoxels = bind(
                linker, dispatch, NativeAbi.Api.OCCLUSION_COPY_VOXELS, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        modifiersCreate = bind(linker, dispatch, NativeAbi.Api.MODIFIERS_CREATE, ofInt(JAVA_LONG, ADDRESS));
        modifiersDestroy = bind(linker, dispatch, NativeAbi.Api.MODIFIERS_DESTROY, ofVoid(ADDRESS));
        modifiersAdd = bind(linker, dispatch, NativeAbi.Api.MODIFIERS_ADD, ofInt(ADDRESS, ADDRESS, ADDRESS));
        modifiersUpdate = bind(linker, dispatch, NativeAbi.Api.MODIFIERS_UPDATE, ofInt(ADDRESS, ADDRESS));
        modifiersRemove = bind(linker, dispatch, NativeAbi.Api.MODIFIERS_REMOVE, ofInt(ADDRESS, JAVA_LONG));
        modifiersClear = bind(linker, dispatch, NativeAbi.Api.MODIFIERS_CLEAR, ofInt(ADDRESS));
        modifiersRevision = bind(linker, dispatch, NativeAbi.Api.MODIFIERS_REVISION, ofInt(ADDRESS, ADDRESS));
        modifiersPathAffected = bind(
                linker, dispatch, NativeAbi.Api.MODIFIERS_PATH_AFFECTED, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        modifiersSnapshot = bind(linker, dispatch, NativeAbi.Api.MODIFIERS_SNAPSHOT, ofInt(ADDRESS, ADDRESS));
        modifierSnapshotDestroy = bind(linker, dispatch, NativeAbi.Api.MODIFIER_SNAPSHOT_DESTROY, ofVoid(ADDRESS));
        modifierSnapshotInfo = bind(linker, dispatch, NativeAbi.Api.MODIFIER_SNAPSHOT_INFO, ofInt(ADDRESS, ADDRESS));
        modifierSnapshotVolume =
                bind(linker, dispatch, NativeAbi.Api.MODIFIER_SNAPSHOT_VOLUME, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        modifierSnapshotSample = bind(
                linker, dispatch, NativeAbi.Api.MODIFIER_SNAPSHOT_SAMPLE, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        modifierSnapshotPolicy =
                bind(linker, dispatch, NativeAbi.Api.MODIFIER_SNAPSHOT_POLICY, ofInt(ADDRESS, ADDRESS, ADDRESS));
        queryPolicyRetain = bind(linker, dispatch, NativeAbi.Api.QUERY_POLICY_RETAIN, ofInt(ADDRESS, ADDRESS));
        queryPolicyEvaluate =
                bind(linker, dispatch, NativeAbi.Api.QUERY_POLICY_EVALUATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        resolutionCreate = bind(linker, dispatch, NativeAbi.Api.RESOLUTION_CREATE, ofInt(ADDRESS));
        resolutionDestroy = bind(linker, dispatch, NativeAbi.Api.RESOLUTION_DESTROY, ofVoid(ADDRESS));
        resolutionBuild = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESOLUTION_BUILD,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        resolutionFindPath =
                bind(linker, dispatch, NativeAbi.Api.RESOLUTION_FIND_PATH, ofInt(ADDRESS, ADDRESS, ADDRESS));
        resolutionClear = bind(linker, dispatch, NativeAbi.Api.RESOLUTION_CLEAR, ofInt(ADDRESS));
        resolutionInfo = bind(linker, dispatch, NativeAbi.Api.RESOLUTION_INFO, ofInt(ADDRESS, ADDRESS));
        resolutionRegion = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESOLUTION_REGION,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, JAVA_LONG));
        resolutionProvider =
                bind(linker, dispatch, NativeAbi.Api.RESOLUTION_PROVIDER, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        resolutionProviderAt =
                bind(linker, dispatch, NativeAbi.Api.RESOLUTION_PROVIDER_AT, ofInt(ADDRESS, ADDRESS, ADDRESS));
        volumeCaptureProvider = bind(linker, dispatch, NativeAbi.Api.VOLUME_CAPTURE_PROVIDER, ofInt(ADDRESS, ADDRESS));
        providerVolumeView = bind(linker, dispatch, NativeAbi.Api.PROVIDER_VOLUME_VIEW, ofInt(ADDRESS, ADDRESS));
        surfaceStreamingCreate =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_CREATE, ofInt(ADDRESS, ADDRESS));
        surfaceStreamingDestroy = bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_DESTROY, ofVoid(ADDRESS));
        surfaceStreamingRegister =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_REGISTER, ofInt(ADDRESS, ADDRESS));
        surfaceStreamingUnregister =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_UNREGISTER, ofInt(ADDRESS, JAVA_LONG));
        surfaceStreamingAddInvoker =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_ADD_INVOKER, ofInt(ADDRESS, ADDRESS, ADDRESS));
        surfaceStreamingUpdateInvoker =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_UPDATE_INVOKER, ofInt(ADDRESS, ADDRESS));
        surfaceStreamingRemoveInvoker =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_REMOVE_INVOKER, ofInt(ADDRESS, JAVA_LONG));
        surfaceStreamingUpdate = bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_UPDATE, ofInt(ADDRESS));
        surfaceStreamingClear = bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_CLEAR, ofInt(ADDRESS));
        surfaceStreamingRebuild = bind(
                linker,
                dispatch,
                NativeAbi.Api.SURFACE_STREAMING_REBUILD,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG));
        surfaceStreamingFindPath =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_FIND_PATH, ofInt(ADDRESS, ADDRESS, ADDRESS));
        surfaceStreamingProject =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_PROJECT, ofInt(ADDRESS, ADDRESS, ADDRESS));
        surfaceStreamingTile =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_TILE, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        surfaceStreamingStats = bind(linker, dispatch, NativeAbi.Api.SURFACE_STREAMING_STATS, ofInt(ADDRESS, ADDRESS));
        surfaceLoadComplete =
                bind(linker, dispatch, NativeAbi.Api.SURFACE_LOAD_COMPLETE, ofInt(ADDRESS, ADDRESS, JAVA_LONG));
        streamingDestroy = bind(linker, dispatch, NativeAbi.Api.STREAMING_DESTROY, ofVoid(ADDRESS));
        streamingRegisterChunk =
                bind(linker, dispatch, NativeAbi.Api.STREAMING_REGISTER_CHUNK, ofInt(ADDRESS, ADDRESS));
        streamingUnregisterChunk =
                bind(linker, dispatch, NativeAbi.Api.STREAMING_UNREGISTER_CHUNK, ofInt(ADDRESS, JAVA_LONG));
        streamingAddInvoker =
                bind(linker, dispatch, NativeAbi.Api.STREAMING_ADD_INVOKER, ofInt(ADDRESS, ADDRESS, ADDRESS));
        streamingUpdateInvoker =
                bind(linker, dispatch, NativeAbi.Api.STREAMING_UPDATE_INVOKER, ofInt(ADDRESS, ADDRESS));
        streamingRemoveInvoker =
                bind(linker, dispatch, NativeAbi.Api.STREAMING_REMOVE_INVOKER, ofInt(ADDRESS, JAVA_LONG));
        streamingUpdate = bind(linker, dispatch, NativeAbi.Api.STREAMING_UPDATE, ofInt(ADDRESS));
        streamingClear = bind(linker, dispatch, NativeAbi.Api.STREAMING_CLEAR, ofInt(ADDRESS));
        streamingGetStats = bind(linker, dispatch, NativeAbi.Api.STREAMING_GET_STATS, ofInt(ADDRESS, ADDRESS));
        streamingLoadedChunks = bind(
                linker, dispatch, NativeAbi.Api.STREAMING_LOADED_CHUNKS, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        streamingCaptureSnapshot =
                bind(linker, dispatch, NativeAbi.Api.STREAMING_CAPTURE_SNAPSHOT, ofInt(ADDRESS, ADDRESS));
        chunkRead = bind(linker, dispatch, NativeAbi.Api.CHUNK_READ, ofInt(ADDRESS, ADDRESS, ADDRESS));
        chunkWrite = bind(linker, dispatch, NativeAbi.Api.CHUNK_WRITE, ofInt(ADDRESS, ADDRESS));
        chunkGetInfo = bind(linker, dispatch, NativeAbi.Api.CHUNK_GET_INFO, ofInt(ADDRESS, ADDRESS));
        chunkGetVolume = bind(linker, dispatch, NativeAbi.Api.CHUNK_GET_VOLUME, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        chunkAddVolume = bind(linker, dispatch, NativeAbi.Api.CHUNK_ADD_VOLUME, ofInt(ADDRESS, ADDRESS));
        chunkClearVolumes = bind(linker, dispatch, NativeAbi.Api.CHUNK_CLEAR_VOLUMES, ofInt(ADDRESS));
        chunkSetBoundaries =
                bind(linker, dispatch, NativeAbi.Api.CHUNK_SET_BOUNDARIES, ofInt(ADDRESS, ADDRESS, JAVA_LONG));
        chunkGetBoundary = bind(
                linker,
                dispatch,
                NativeAbi.Api.CHUNK_GET_BOUNDARY,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, JAVA_LONG));
        chunkReplaceOccupied = bind(
                linker,
                dispatch,
                NativeAbi.Api.CHUNK_REPLACE_OCCUPIED,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        worldArchiveCreate = bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_CREATE, ofInt(ADDRESS));
        worldArchiveDestroy = bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_DESTROY, ofVoid(ADDRESS));
        worldArchiveRead = bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_READ, ofInt(ADDRESS, ADDRESS, ADDRESS));
        worldArchiveWrite = bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_WRITE, ofInt(ADDRESS, ADDRESS));
        worldArchiveAddChunk = bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_ADD_CHUNK, ofInt(ADDRESS, ADDRESS));
        worldArchivePrepare = bind(
                linker,
                dispatch,
                NativeAbi.Api.WORLD_ARCHIVE_PREPARE,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_INT, ADDRESS));
        worldArchiveAddDelta = bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_ADD_DELTA, ofInt(ADDRESS, ADDRESS));
        worldArchiveApplyDeltas =
                bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_APPLY_DELTAS, ofInt(ADDRESS, ADDRESS));
        worldArchiveInstall = bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_INSTALL, ofInt(ADDRESS, ADDRESS));
        worldArchiveClear = bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_CLEAR, ofInt(ADDRESS));
        worldArchiveGetInfo = bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_GET_INFO, ofInt(ADDRESS, ADDRESS));
        worldArchiveGetChunk =
                bind(linker, dispatch, NativeAbi.Api.WORLD_ARCHIVE_GET_CHUNK, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        worldArchiveGetDelta = bind(
                linker,
                dispatch,
                NativeAbi.Api.WORLD_ARCHIVE_GET_DELTA,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, JAVA_LONG));
        streamingRoute =
                bind(linker, dispatch, NativeAbi.Api.STREAMING_ROUTE, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        connectivityCreate = bind(linker, dispatch, NativeAbi.Api.CONNECTIVITY_CREATE, ofInt(ADDRESS));
        connectivityDestroy = bind(linker, dispatch, NativeAbi.Api.CONNECTIVITY_DESTROY, ofVoid(ADDRESS));
        connectivityRebuild = bind(linker, dispatch, NativeAbi.Api.CONNECTIVITY_REBUILD, ofInt(ADDRESS, ADDRESS));
        connectivityClear = bind(linker, dispatch, NativeAbi.Api.CONNECTIVITY_CLEAR, ofInt(ADDRESS));
        connectivityGetInfo = bind(linker, dispatch, NativeAbi.Api.CONNECTIVITY_GET_INFO, ofInt(ADDRESS, ADDRESS));
        connectivityCopyNodes = bind(
                linker, dispatch, NativeAbi.Api.CONNECTIVITY_COPY_NODES, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        connectivityCopyPortals = bind(
                linker,
                dispatch,
                NativeAbi.Api.CONNECTIVITY_COPY_PORTALS,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        connectivityRouteNodes = bind(
                linker,
                dispatch,
                NativeAbi.Api.CONNECTIVITY_ROUTE_NODES,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        connectivityRoutePoints = bind(
                linker, dispatch, NativeAbi.Api.CONNECTIVITY_ROUTE_POINTS, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        coarseRouteDestroy = bind(linker, dispatch, NativeAbi.Api.COARSE_ROUTE_DESTROY, ofVoid(ADDRESS));
        coarseRouteGetInfo = bind(linker, dispatch, NativeAbi.Api.COARSE_ROUTE_GET_INFO, ofInt(ADDRESS, ADDRESS));
        coarseRouteCopyNodes = bind(
                linker, dispatch, NativeAbi.Api.COARSE_ROUTE_COPY_NODES, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        coarseRouteCopyPortals = bind(
                linker,
                dispatch,
                NativeAbi.Api.COARSE_ROUTE_COPY_PORTALS,
                ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        pathCreateData = bind(linker, dispatch, NativeAbi.Api.PATH_CREATE_DATA, ofInt(ADDRESS, ADDRESS));
        pathCaptureData = bind(linker, dispatch, NativeAbi.Api.PATH_CAPTURE_DATA, ofInt(ADDRESS, ADDRESS, ADDRESS));
        pathDataDestroy = bind(linker, dispatch, NativeAbi.Api.PATH_DATA_DESTROY, ofVoid(ADDRESS));
        pathWriteResult = bind(linker, dispatch, NativeAbi.Api.PATH_WRITE_RESULT, ofInt(ADDRESS, ADDRESS));
        providerCreate = bind(linker, dispatch, NativeAbi.Api.PROVIDER_CREATE, ofInt(ADDRESS, ADDRESS));
        providerDestroy = bind(linker, dispatch, NativeAbi.Api.PROVIDER_DESTROY, ofVoid(ADDRESS));
        providerFindPath = bind(linker, dispatch, NativeAbi.Api.PROVIDER_FIND_PATH, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineAddProvider = bind(linker, dispatch, NativeAbi.Api.ENGINE_ADD_PROVIDER, ofInt(ADDRESS, ADDRESS, ADDRESS));
        motionModelCopyName = bind(
                linker, dispatch, NativeAbi.Api.MOTION_MODEL_COPY_NAME, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        motionModelGroundVehicle =
                bind(linker, dispatch, NativeAbi.Api.MOTION_MODEL_GROUND_VEHICLE, ofInt(ADDRESS, ADDRESS));
        motionModelSixDof = bind(linker, dispatch, NativeAbi.Api.MOTION_MODEL_SIX_DOF, ofInt(ADDRESS, ADDRESS));
        motionModelCustom = bind(linker, dispatch, NativeAbi.Api.MOTION_MODEL_CUSTOM, ofInt(ADDRESS, ADDRESS));
        motionModelDestroy = bind(linker, dispatch, NativeAbi.Api.MOTION_MODEL_DESTROY, ofVoid(ADDRESS));
        drivenStep = bind(linker, dispatch, NativeAbi.Api.DRIVEN_STEP, ofInt(ADDRESS, JAVA_FLOAT, ADDRESS));
        drivenSchedule = bind(
                linker, dispatch, NativeAbi.Api.DRIVEN_SCHEDULE, ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        drivenReservedStep = bind(
                linker,
                dispatch,
                NativeAbi.Api.DRIVEN_RESERVED_STEP,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        engineModelRecoverReservations = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_MODEL_RECOVER_RESERVATIONS,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS));
        engineModelReplanReservations = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_MODEL_REPLAN_RESERVATIONS,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS));
        engineModelNavigateReservations = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_MODEL_NAVIGATE_RESERVATIONS,
                ofInt(
                        ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG,
                        ADDRESS));
        engineModelNavigateFormation = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_MODEL_NAVIGATE_FORMATION,
                ofInt(
                        ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS,
                        ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS));
        engineModelReconsiderReservations = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_MODEL_RECONSIDER_RESERVATIONS,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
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
        actionTrajectoryCreate = bind(
                linker,
                dispatch,
                NativeAbi.Api.ACTION_TRAJECTORY_CREATE,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        actionTrajectoryDestroy = bind(linker, dispatch, NativeAbi.Api.ACTION_TRAJECTORY_DESTROY, ofVoid(ADDRESS));
        actionTrajectorySample =
                bind(linker, dispatch, NativeAbi.Api.ACTION_TRAJECTORY_SAMPLE, ofInt(ADDRESS, JAVA_FLOAT, ADDRESS));
        actionTrajectoryCustom =
                bind(linker, dispatch, NativeAbi.Api.ACTION_TRAJECTORY_CUSTOM, ofInt(ADDRESS, ADDRESS));
        engineCapturePlayback =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_CAPTURE_PLAYBACK, ofInt(ADDRESS, ADDRESS, ADDRESS));
        reservationsComparePrepared = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_COMPARE_PREPARED,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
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
        playbackSchedule = bind(
                linker,
                dispatch,
                NativeAbi.Api.PLAYBACK_SCHEDULE,
                ofInt(
                        ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS,
                        ADDRESS));
        domainRoutesCreate =
                bind(linker, dispatch, NativeAbi.Api.DOMAIN_ROUTES_CREATE, ofInt(ADDRESS, JAVA_INT, ADDRESS));
        domainRoutesDestroy = bind(linker, dispatch, NativeAbi.Api.DOMAIN_ROUTES_DESTROY, ofVoid(ADDRESS));
        domainRoutesClear = bind(linker, dispatch, NativeAbi.Api.DOMAIN_ROUTES_CLEAR, ofInt(ADDRESS));
        providerRoutesCopy = bind(linker, dispatch, NativeAbi.Api.PROVIDER_ROUTES_COPY, ofInt(ADDRESS, ADDRESS));
        flowCopyPositions = bind(
                linker, dispatch, NativeAbi.Api.FLOW_COPY_POSITIONS, ofInt(ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS));
        providerRoutesSource = bind(linker, dispatch, NativeAbi.Api.PROVIDER_ROUTES_SOURCE, ofInt(ADDRESS, ADDRESS));
        providerRoutesCreate = bind(
                linker, dispatch, NativeAbi.Api.PROVIDER_ROUTES_CREATE, ofInt(ADDRESS, ADDRESS, JAVA_INT, ADDRESS));
        providerRoutesDestroy =
                bind(linker, dispatch, NativeAbi.Api.PROVIDER_ROUTES_DESTROY, FunctionDescriptor.ofVoid(ADDRESS));
        providerRoutesFind =
                bind(linker, dispatch, NativeAbi.Api.PROVIDER_ROUTES_FIND, ofInt(ADDRESS, ADDRESS, ADDRESS));
        providerRoutesField =
                bind(linker, dispatch, NativeAbi.Api.PROVIDER_ROUTES_FIELD, ofInt(ADDRESS, ADDRESS, ADDRESS));
        providerRoutesInfo = bind(linker, dispatch, NativeAbi.Api.PROVIDER_ROUTES_INFO, ofInt(ADDRESS, ADDRESS));
        providerRoutesClear = bind(linker, dispatch, NativeAbi.Api.PROVIDER_ROUTES_CLEAR, ofInt(ADDRESS));
        domainRoutesProviderInfo =
                bind(linker, dispatch, NativeAbi.Api.DOMAIN_ROUTES_PROVIDER_INFO, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        domainRoutesInfo = bind(linker, dispatch, NativeAbi.Api.DOMAIN_ROUTES_INFO, ofInt(ADDRESS, ADDRESS));
        engineSetDomainRoutes =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_SET_DOMAIN_ROUTES, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineUpdateAction = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_UPDATE_ACTION,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, JAVA_LONG, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        avoidanceBeginIntentStep = bind(
                linker,
                dispatch,
                NativeAbi.Api.AVOIDANCE_BEGIN_INTENT_STEP,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_INT, ADDRESS, ADDRESS));
        avoidanceFinishIntentStep = bind(
                linker,
                dispatch,
                NativeAbi.Api.AVOIDANCE_FINISH_INTENT_STEP,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        avoidanceCaptureIntents = bind(
                linker,
                dispatch,
                NativeAbi.Api.AVOIDANCE_CAPTURE_INTENTS,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_INT, JAVA_INT, ADDRESS, ADDRESS));
        preparedAvoidanceIntentsExecute =
                bind(linker, dispatch, NativeAbi.Api.PREPARED_AVOIDANCE_INTENTS_EXECUTE, ofInt(ADDRESS));
        preparedAvoidanceIntentsInfo =
                bind(linker, dispatch, NativeAbi.Api.PREPARED_AVOIDANCE_INTENTS_INFO, ofInt(ADDRESS, ADDRESS, ADDRESS));
        preparedAvoidanceIntentsDestroy =
                bind(linker, dispatch, NativeAbi.Api.PREPARED_AVOIDANCE_INTENTS_DESTROY, ofInt(ADDRESS));
        avoidanceRetainPreparedIntents = bind(
                linker, dispatch, NativeAbi.Api.AVOIDANCE_RETAIN_PREPARED_INTENTS, ofInt(ADDRESS, ADDRESS, ADDRESS));
        avoidanceAdmitPreparedIntents = bind(
                linker,
                dispatch,
                NativeAbi.Api.AVOIDANCE_ADMIT_PREPARED_INTENTS,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS));
        avoidanceStepIntents = bind(
                linker,
                dispatch,
                NativeAbi.Api.AVOIDANCE_STEP_INTENTS,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        avoidanceMotionState =
                bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_MOTION_STATE, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        trafficCompareForecasts = bind(
                linker,
                dispatch,
                NativeAbi.Api.TRAFFIC_COMPARE_FORECASTS,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        cancellationCreate = bind(linker, dispatch, NativeAbi.Api.CANCELLATION_CREATE, ofInt(ADDRESS));
        cancellationCancel = bind(linker, dispatch, NativeAbi.Api.CANCELLATION_CANCEL, ofInt(ADDRESS));
        cancellationDestroy = bind(linker, dispatch, NativeAbi.Api.CANCELLATION_DESTROY, ofVoid(ADDRESS));
        movingFormationStep = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOVING_FORMATION_STEP,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        trajectorySampleSpan = bind(
                linker, dispatch, NativeAbi.Api.TRAJECTORY_SAMPLE_SPAN, ofInt(ADDRESS, JAVA_LONG, JAVA_FLOAT, ADDRESS));
        enginePrepareMovingFormation = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_PREPARE_MOVING_FORMATION,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        engineUpdateMovingFormation = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_UPDATE_MOVING_FORMATION,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        avoidanceObserveMotion = bind(
                linker,
                dispatch,
                NativeAbi.Api.AVOIDANCE_OBSERVE_MOTION,
                ofInt(ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS));
        avoidanceUpdateMotion =
                bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_UPDATE_MOTION, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        avoidanceClearMotion = bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_CLEAR_MOTION, ofInt(ADDRESS, JAVA_LONG));
        avoidanceLastStep = bind(linker, dispatch, NativeAbi.Api.AVOIDANCE_LAST_STEP, ofInt(ADDRESS, ADDRESS));
        reservationsPreviewCatalog = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_PREVIEW_CATALOG,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        reservationsPublishCatalog = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_PUBLISH_CATALOG,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        engineReplanCatalog = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_REPLAN_CATALOG,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        engineNavigateCatalog = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_NAVIGATE_CATALOG,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));

        reservationsPreviewCbs = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_PREVIEW_CBS,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        reservationsPublishPrepared = bind(
                linker,
                dispatch,
                NativeAbi.Api.RESERVATIONS_PUBLISH_PREPARED,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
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

        drivenRecover = bind(
                linker, dispatch, NativeAbi.Api.DRIVEN_RECOVER, ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        motionModelDrive = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOTION_MODEL_DRIVE,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        motionModelStep = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOTION_MODEL_STEP,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        motionModelRegistryCreate = bind(linker, dispatch, NativeAbi.Api.MOTION_MODEL_REGISTRY_CREATE, ofInt(ADDRESS));
        motionModelRegistryDestroy =
                bind(linker, dispatch, NativeAbi.Api.MOTION_MODEL_REGISTRY_DESTROY, ofVoid(ADDRESS));
        motionModelRegistryRegister = bind(
                linker, dispatch, NativeAbi.Api.MOTION_MODEL_REGISTRY_REGISTER, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        motionModelRegistryUnregister =
                bind(linker, dispatch, NativeAbi.Api.MOTION_MODEL_REGISTRY_UNREGISTER, ofInt(ADDRESS, JAVA_LONG));
        motionModelRegistryResolve =
                bind(linker, dispatch, NativeAbi.Api.MOTION_MODEL_REGISTRY_RESOLVE, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        motionModelRegistryCopyIds = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOTION_MODEL_REGISTRY_COPY_IDS,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        motionModelRegistryClear = bind(linker, dispatch, NativeAbi.Api.MOTION_MODEL_REGISTRY_CLEAR, ofInt(ADDRESS));
        smoothingStrategyCreate =
                bind(linker, dispatch, NativeAbi.Api.SMOOTHING_STRATEGY_CREATE, ofInt(ADDRESS, ADDRESS));
        smoothingStrategyDestroy = bind(linker, dispatch, NativeAbi.Api.SMOOTHING_STRATEGY_DESTROY, ofVoid(ADDRESS));
        trajectoryCreateCustom = bind(
                linker,
                dispatch,
                NativeAbi.Api.TRAJECTORY_CREATE_CUSTOM,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        movementSetTrajectoryCustom = bind(
                linker,
                dispatch,
                NativeAbi.Api.MOVEMENT_SET_TRAJECTORY_CUSTOM,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        queryPolicyCreate = bind(linker, dispatch, NativeAbi.Api.QUERY_POLICY_CREATE, ofInt(ADDRESS, ADDRESS));
        queryPolicyDestroy = bind(linker, dispatch, NativeAbi.Api.QUERY_POLICY_DESTROY, ofVoid(ADDRESS));
        queryCapabilities = bind(linker, dispatch, NativeAbi.Api.QUERY_CAPABILITIES, ofInt(JAVA_LONG, ADDRESS));
        engineQueryCapabilities =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_QUERY_CAPABILITIES, ofInt(ADDRESS, ADDRESS, ADDRESS));
        volumeInspect = bind(linker, dispatch, NativeAbi.Api.VOLUME_INSPECT, ofInt(ADDRESS, ADDRESS, ADDRESS));
        groundInspect = bind(linker, dispatch, NativeAbi.Api.GROUND_INSPECT, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineInspect = bind(linker, dispatch, NativeAbi.Api.ENGINE_INSPECT, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        inspectionDestroy =
                bind(linker, dispatch, NativeAbi.Api.INSPECTION_DESTROY, FunctionDescriptor.ofVoid(ADDRESS));
        inspectionGetInfo = bind(linker, dispatch, NativeAbi.Api.INSPECTION_GET_INFO, ofInt(ADDRESS, ADDRESS));
        inspectionGetPrimitive =
                bind(linker, dispatch, NativeAbi.Api.INSPECTION_GET_PRIMITIVE, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        groundCaptureDebug = bind(linker, dispatch, NativeAbi.Api.GROUND_CAPTURE_DEBUG, ofInt(ADDRESS, ADDRESS));
        groundDebugDestroy = bind(linker, dispatch, NativeAbi.Api.GROUND_DEBUG_DESTROY, ofVoid(ADDRESS));
        groundDebugGetInfo = bind(linker, dispatch, NativeAbi.Api.GROUND_DEBUG_GET_INFO, ofInt(ADDRESS, ADDRESS));
        groundDebugGetTile =
                bind(linker, dispatch, NativeAbi.Api.GROUND_DEBUG_GET_TILE, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        groundDebugGetPolygon =
                bind(linker, dispatch, NativeAbi.Api.GROUND_DEBUG_GET_POLYGON, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        groundDebugGetLink =
                bind(linker, dispatch, NativeAbi.Api.GROUND_DEBUG_GET_LINK, ofInt(ADDRESS, JAVA_LONG, ADDRESS));
        engineCreate = bind(linker, dispatch, NativeAbi.Api.ENGINE_CREATE, ofInt(ADDRESS, ADDRESS));
        engineDestroy = bind(linker, dispatch, NativeAbi.Api.ENGINE_DESTROY, ofVoid(ADDRESS));
        engineAddVolume = bind(linker, dispatch, NativeAbi.Api.ENGINE_ADD_VOLUME, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineBuildSurface = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_BUILD_SURFACE,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        engineBuildGround = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_BUILD_GROUND,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS));
        engineRemoveRegion = bind(linker, dispatch, NativeAbi.Api.ENGINE_REMOVE_REGION, ofInt(ADDRESS, ADDRESS));
        engineAgentCreate =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_AGENT_CREATE, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        engineAgentDestroy = bind(linker, dispatch, NativeAbi.Api.ENGINE_AGENT_DESTROY, ofInt(ADDRESS, ADDRESS));
        engineNavigate = bind(
                linker, dispatch, NativeAbi.Api.ENGINE_NAVIGATE, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        engineCancel = bind(linker, dispatch, NativeAbi.Api.ENGINE_CANCEL, ofInt(ADDRESS, ADDRESS));
        engineUpdate = bind(
                linker, dispatch, NativeAbi.Api.ENGINE_UPDATE, ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        engineGetStatus = bind(linker, dispatch, NativeAbi.Api.ENGINE_GET_STATUS, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineGetRoute = bind(linker, dispatch, NativeAbi.Api.ENGINE_GET_ROUTE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineCaptureGroundDebug =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_CAPTURE_GROUND_DEBUG, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineGetGroundInfo =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_GET_GROUND_INFO, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineNavigateQuery =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_NAVIGATE_QUERY, ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        engineBuildVolume = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_BUILD_VOLUME,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS));
        engineConnectRegions =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_CONNECT_REGIONS, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineBuildGroundStream = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_BUILD_GROUND_STREAM,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        engineSynchronizeGroundStream = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_SYNCHRONIZE_GROUND_STREAM,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        movementGetProgress = bind(linker, dispatch, NativeAbi.Api.MOVEMENT_GET_PROGRESS, ofInt(ADDRESS, ADDRESS));
        engineGetGroundStreamState =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_GET_GROUND_STREAM_STATE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineConnectGuidedRegions = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_CONNECT_GUIDED_REGIONS,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_FLOAT, ADDRESS));
        engineBuildGroundLod = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_BUILD_GROUND_LOD,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        engineNavigateAsync = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_NAVIGATE_ASYNC,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        engineNavigateThrough = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_NAVIGATE_THROUGH,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS));
        engineAppendDestination =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_APPEND_DESTINATION, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineRequestDestroy = bind(linker, dispatch, NativeAbi.Api.ENGINE_REQUEST_DESTROY, ofVoid(ADDRESS));
        engineRequestId = bind(linker, dispatch, NativeAbi.Api.ENGINE_REQUEST_ID, ofLong(ADDRESS));
        engineRequestState = bind(linker, dispatch, NativeAbi.Api.ENGINE_REQUEST_STATE, ofInt(ADDRESS));
        engineRequestCancel = bind(linker, dispatch, NativeAbi.Api.ENGINE_REQUEST_CANCEL, ofInt(ADDRESS));
        engineRequestWait = bind(linker, dispatch, NativeAbi.Api.ENGINE_REQUEST_WAIT, ofInt(ADDRESS, JAVA_LONG));
        engineRequestGetResult =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_REQUEST_GET_RESULT, ofInt(ADDRESS, ADDRESS));
        engineNotifyChanged = bind(linker, dispatch, NativeAbi.Api.ENGINE_NOTIFY_CHANGED, ofInt(ADDRESS, ADDRESS));
        engineGetRuntimeStats = bind(linker, dispatch, NativeAbi.Api.ENGINE_GET_RUNTIME_STATS, ofInt(ADDRESS, ADDRESS));
        engineObserveTemporaryObstacle = bind(
                linker, dispatch, NativeAbi.Api.ENGINE_OBSERVE_TEMPORARY_OBSTACLE, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineRemoveTemporaryObstacle =
                bind(linker, dispatch, NativeAbi.Api.ENGINE_REMOVE_TEMPORARY_OBSTACLE, ofInt(ADDRESS, JAVA_LONG));

        NativeVersion loadedVersion = version();
        if (loadedVersion.abiMajor() != REQUIRED_ABI_MAJOR || loadedVersion.abiMinor() < REQUIRED_ABI_MINOR) {
            throw new IllegalStateException("native ABI " + loadedVersion.abiMajor() + "." + loadedVersion.abiMinor()
                    + " is incompatible with Java binding " + REQUIRED_ABI_MAJOR + "."
                    + REQUIRED_ABI_MINOR);
        }
    }

    public void streamingResidency(MemorySegment owner, MemorySegment data) {
        check(intCall(streamingResidency, owner, data));
    }

    public void streamingResidencyHint(MemorySegment owner, long id, MemorySegment data) {
        check(intCall(streamingResidencyHint, owner, id, data));
    }

    public void streamingInvokerVelocity(MemorySegment owner, long id, MemorySegment data) {
        check(intCall(streamingInvokerVelocity, owner, id, data));
    }

    public void surfaceStreamingResidency(MemorySegment owner, MemorySegment data) {
        check(intCall(surfaceStreamingResidency, owner, data));
    }

    public void surfaceStreamingResidencyHint(MemorySegment owner, long id, MemorySegment data) {
        check(intCall(surfaceStreamingResidencyHint, owner, id, data));
    }

    public void surfaceStreamingInvokerVelocity(MemorySegment owner, long id, MemorySegment data) {
        check(intCall(surfaceStreamingInvokerVelocity, owner, id, data));
    }

    public Path library() {
        return library;
    }

    public NativeVersion version() {
        int major = intCall(apiVersion);
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment info = NativeStructures.structure(arena, NativeAbi.Size.VERSION_INFO);
            check(intCall(getVersion, info));
            if (major != info.get(JAVA_INT, NativeAbi.VersionInfo.API_MAJOR)) {
                throw new IllegalStateException("native ABI bootstrap and version structure disagree");
            }
            long capabilityBits = info.get(JAVA_LONG, NativeAbi.VersionInfo.CAPABILITIES);
            EnumSet<NativeVersion.Capability> capabilities = EnumSet.noneOf(NativeVersion.Capability.class);
            for (NativeVersion.Capability capability : NativeVersion.Capability.values()) {
                if ((capabilityBits & capabilityMask(capability)) != 0L) {
                    capabilities.add(capability);
                }
            }
            return new NativeVersion(
                    info.get(JAVA_INT, NativeAbi.VersionInfo.API_MAJOR),
                    info.get(JAVA_INT, NativeAbi.VersionInfo.API_MINOR),
                    info.get(JAVA_INT, NativeAbi.VersionInfo.API_PATCH),
                    info.get(JAVA_INT, NativeAbi.VersionInfo.PRODUCT_MAJOR),
                    info.get(JAVA_INT, NativeAbi.VersionInfo.PRODUCT_MINOR),
                    info.get(JAVA_INT, NativeAbi.VersionInfo.PRODUCT_PATCH),
                    capabilities);
        }
    }

    public MemorySegment volumeCreate(MemorySegment config, Arena arena) {
        MemorySegment output = arena.allocate(ADDRESS);
        check(intCall(volumeCreate, config, output));
        return requireHandle(output.get(ADDRESS, 0), "volume");
    }

    public void volumeDestroy(MemorySegment handle) {
        voidCall(volumeDestroy, handle);
    }

    public long volumeId(MemorySegment handle) {
        return longCall(volumeId, handle);
    }

    public void volumeSetOccupied(MemorySegment handle, int x, int y, int z, boolean occupied) {
        check(intCall(volumeSetOccupied, handle, x, y, z, occupied ? 1 : 0));
    }

    public long volumeReplaceOccupied(MemorySegment handle, Bounds3 area, List<VoxelCoordinate> occupiedCoordinates) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment nativeArea = arena.allocate(NativeAbi.Size.AABB, 4);
            NativeGeometry.writeBounds(nativeArea, 0, area);
            MemorySegment coordinates = NativeGeometry.writeVoxelCoordinates(arena, occupiedCoordinates);
            MemorySegment changed = arena.allocate(JAVA_LONG);
            check(intCall(
                    volumeReplaceOccupied,
                    handle,
                    nativeArea,
                    coordinates,
                    (long) occupiedCoordinates.size(),
                    changed));
            return changed.get(JAVA_LONG, 0);
        }
    }

    public MemorySegment pathFind(MemorySegment volume, MemorySegment query, Arena arena) {
        return outputHandle(pathFind, "path", arena, volume, query);
    }

    public void pathDestroy(MemorySegment handle) {
        voidCall(pathDestroy, handle);
    }

    public long pathCount(MemorySegment path, Arena arena) {
        return readCount(pathGetCount, path, arena);
    }

    public void pathPoint(MemorySegment path, long index, MemorySegment output) {
        check(intCall(pathGetPoint, path, index, output));
    }

    public void pathInfo(MemorySegment path, MemorySegment output) {
        check(intCall(pathGetInfo, path, output));
    }

    public MemorySegment worldCreate(MemorySegment config, Arena arena) {
        return outputHandle(worldCreate, "world", arena, config);
    }

    public void worldDestroy(MemorySegment handle) {
        voidCall(worldDestroy, handle);
    }

    public void worldAddVolume(MemorySegment world, MemorySegment volume) {
        check(intCall(worldAddVolume, world, volume));
    }

    public void worldRemoveVolume(MemorySegment world, long volume) {
        check(intCall(worldRemoveVolume, world, volume));
    }

    public MemorySegment worldCaptureSnapshot(MemorySegment world, Arena arena) {
        return outputHandle(worldCaptureSnapshot, "snapshot", arena, world);
    }

    public void snapshotDestroy(MemorySegment handle) {
        voidCall(snapshotDestroy, handle);
    }

    public void snapshotInfo(MemorySegment snapshot, MemorySegment output) {
        check(intCall(snapshotGetInfo, snapshot, output));
    }

    public MemorySegment snapshotFindPath(MemorySegment snapshot, MemorySegment query, Arena arena) {
        return outputHandle(snapshotFindPath, "path", arena, snapshot, query);
    }

    public MemorySegment schedulerCreate(MemorySegment config, Arena arena) {
        return outputHandle(schedulerCreate, "scheduler", arena, config);
    }

    public void schedulerDestroy(MemorySegment handle) {
        voidCall(schedulerDestroy, handle);
    }

    public void schedulerStats(MemorySegment scheduler, MemorySegment output) {
        check(intCall(schedulerGetStats, scheduler, output));
    }

    public MemorySegment schedulerSubmit(
            MemorySegment scheduler, MemorySegment snapshot, MemorySegment query, Arena arena) {
        return outputHandle(schedulerSubmit, "query", arena, scheduler, snapshot, query);
    }

    public void queryDestroy(MemorySegment handle) {
        voidCall(queryDestroy, handle);
    }

    public long queryId(MemorySegment query) {
        return longCall(queryId, query);
    }

    public int queryState(MemorySegment query) {
        return intCall(queryState, query);
    }

    public int queryCancel(MemorySegment query) {
        return intCall(queryCancel, query);
    }

    public int queryWait(MemorySegment query, long timeoutMilliseconds) {
        return intCall(queryWait, query, timeoutMilliseconds);
    }

    public MemorySegment queryResult(MemorySegment query, Arena arena) {
        return outputHandle(queryGetResult, "path", arena, query);
    }

    public void orcaCreate(MemorySegment settings, MemorySegment output) {
        check(intCall(orcaCreate, settings, output));
    }

    public void contextSteeringCreate(MemorySegment settings, MemorySegment output) {
        check(intCall(contextSteeringCreate, settings, output));
    }

    public void avoidanceDestroy(MemorySegment system) {
        voidCall(avoidanceDestroy, system);
    }

    public void orcaAddAgent(
            MemorySegment system, MemorySegment position, MemorySegment settings, MemorySegment output) {
        check(intCall(orcaAddAgent, system, position, settings, output));
    }

    public void contextSteeringAddAgent(
            MemorySegment system, MemorySegment position, MemorySegment settings, MemorySegment output) {
        check(intCall(contextSteeringAddAgent, system, position, settings, output));
    }

    public void contextSteeringAddObstacle(
            MemorySegment system,
            MemorySegment position,
            MemorySegment shape,
            MemorySegment velocity,
            MemorySegment output) {
        check(intCall(contextSteeringAddObstacle, system, position, shape, velocity, output));
    }

    public void avoidanceRemoveAgent(MemorySegment system, long agent) {
        check(intCall(avoidanceRemoveAgent, system, agent));
    }

    public void avoidanceGetAgentCount(MemorySegment system, MemorySegment output) {
        check(intCall(avoidanceGetAgentCount, system, output));
    }

    public void avoidanceSetPosition(MemorySegment system, long agent, MemorySegment position) {
        check(intCall(avoidanceSetPosition, system, agent, position));
    }

    public void avoidanceSetPreferredVelocity(MemorySegment system, long agent, MemorySegment velocity) {
        check(intCall(avoidanceSetPreferredVelocity, system, agent, velocity));
    }

    public void contextSteeringSetVelocity(MemorySegment system, long agent, MemorySegment velocity) {
        check(intCall(contextSteeringSetVelocity, system, agent, velocity));
    }

    public void avoidanceSetShape(MemorySegment system, long agent, MemorySegment shape) {
        check(intCall(avoidanceSetShape, system, agent, shape));
    }

    public void avoidanceGetAgentState(MemorySegment system, long agent, MemorySegment output) {
        check(intCall(avoidanceGetAgentState, system, agent, output));
    }

    public void avoidanceStep(MemorySegment system, MemorySegment volume, float boundaryPadding) {
        check(intCall(avoidanceStep, system, volume, boundaryPadding));
    }

    public void contextSteeringSetPair(MemorySegment system, long observer, long neighbour, MemorySegment parameters) {
        check(intCall(contextSteeringSetPair, system, observer, neighbour, parameters));
    }

    public void contextSteeringClearPair(MemorySegment system, long observer, long neighbour) {
        check(intCall(contextSteeringClearPair, system, observer, neighbour));
    }

    public void avoidanceSetIntent(MemorySegment system, long agent, MemorySegment intent, MemorySegment forward) {
        check(intCall(avoidanceSetIntent, system, agent, intent, forward));
    }

    public void steeringEvaluate(MemorySegment observation, MemorySegment config, MemorySegment output) {
        check(intCall(steeringEvaluate, observation, config, output));
    }

    public MemorySegment trajectoryCreate(
            MemorySegment path, MemorySegment volume, MemorySegment config, MemorySegment smoothing, Arena arena) {
        return outputHandle(trajectoryCreateConfigured, "trajectory", arena, path, volume, config, smoothing);
    }

    public void movementSetTrajectory(
            MemorySegment controller,
            MemorySegment path,
            MemorySegment volume,
            MemorySegment config,
            MemorySegment smoothing) {
        check(intCall(movementSetTrajectoryConfigured, controller, path, volume, config, smoothing));
    }

    public MemorySegment trajectoryCreate(MemorySegment path, MemorySegment volume, MemorySegment config, Arena arena) {
        return outputHandle(trajectoryCreate, "trajectory", arena, path, volume, config);
    }

    public void trajectoryDestroy(MemorySegment handle) {
        voidCall(trajectoryDestroy, handle);
    }

    public void trajectoryInfo(MemorySegment trajectory, MemorySegment output) {
        check(intCall(trajectoryGetInfo, trajectory, output));
    }

    public void trajectorySample(MemorySegment trajectory, float distance, MemorySegment output) {
        check(intCall(trajectorySample, trajectory, distance, output));
    }

    public MemorySegment movementCreate(MemorySegment agent, MemorySegment config, Arena arena) {
        return outputHandle(movementCreate, "movement controller", arena, agent, config);
    }

    public void movementDestroy(MemorySegment handle) {
        voidCall(movementDestroy, handle);
    }

    public void movementSetPath(MemorySegment controller, MemorySegment path) {
        check(intCall(movementSetPath, controller, path));
    }

    public void movementSetTrajectory(
            MemorySegment controller, MemorySegment path, MemorySegment volume, MemorySegment config) {
        check(intCall(movementSetTrajectory, controller, path, volume, config));
    }

    public void movementUpdate(MemorySegment controller, MemorySegment state, float deltaTime, MemorySegment output) {
        check(intCall(movementUpdate, controller, state, deltaTime, output));
    }

    public void movementClear(MemorySegment controller) {
        voidCall(movementClear, controller);
    }

    public void movementProgress(MemorySegment controller, MemorySegment output) {
        check(intCall(movementGetProgress, controller, output));
    }

    public MemorySegment groundCreate(
            MemorySegment triangles, long triangleCount, MemorySegment bounds, MemorySegment config, Arena arena) {
        return outputHandle(groundCreate, "ground navigation", arena, triangles, triangleCount, bounds, config);
    }

    public void groundDestroy(MemorySegment handle) {
        voidCall(groundDestroy, handle);
    }

    public void groundInfo(MemorySegment ground, MemorySegment output) {
        check(intCall(groundGetInfo, ground, output));
    }

    public MemorySegment groundFindPath(MemorySegment ground, MemorySegment query, Arena arena) {
        return outputHandle(groundFindPath, "path", arena, ground, query);
    }

    public void motionModelCopyName(MemorySegment model, MemorySegment output, long capacity, MemorySegment count) {
        check(intCall(motionModelCopyName, model, output, capacity, count));
    }

    public MemorySegment motionModelGroundVehicle(MemorySegment a0, Arena arena) {
        return outputHandle(motionModelGroundVehicle, "motion model", arena, a0);
    }

    public MemorySegment motionModelSixDof(MemorySegment a0, Arena arena) {
        return outputHandle(motionModelSixDof, "motion model", arena, a0);
    }

    public MemorySegment plannerBuiltin(int algorithm, Arena arena) {
        return outputHandle(plannerBuiltin, "planner", arena, algorithm);
    }

    public MemorySegment plannerCreate(MemorySegment settings, Arena arena) {
        return outputHandle(plannerCreate, "planner", arena, settings);
    }

    public void plannerDestroy(MemorySegment handle) {
        voidCall(plannerDestroy, handle);
    }

    public MemorySegment plannerFindPath(
            MemorySegment planner, MemorySegment volume, MemorySegment query, Arena arena) {
        return NativeCallbackOwner.invoke(() -> outputHandle(plannerFindPath, "path", arena, planner, volume, query));
    }

    public void plannerGetAlgorithm(MemorySegment planner, MemorySegment output) {
        check(intCall(plannerGetAlgorithm, planner, output));
    }

    public void plannerCopyName(MemorySegment planner, MemorySegment output, long capacity, MemorySegment count) {
        check(intCall(plannerCopyName, planner, output, capacity, count));
    }

    public MemorySegment plannerRegistryCreate(Arena arena) {
        return outputHandle(plannerRegistryCreate, "planner registry", arena);
    }

    public void plannerRegistryDestroy(MemorySegment handle) {
        voidCall(plannerRegistryDestroy, handle);
    }

    public void plannerRegistryRegister(MemorySegment registry, MemorySegment planner, MemorySegment output) {
        check(intCall(plannerRegistryRegister, registry, planner, output));
    }

    public int plannerRegistryUnregister(MemorySegment registry, long id) {
        return intCall(plannerRegistryUnregister, registry, id);
    }

    public int plannerRegistryResolve(MemorySegment registry, long id, MemorySegment output) {
        return intCall(plannerRegistryResolve, registry, id, output);
    }

    public void plannerRegistryContains(MemorySegment registry, long id, MemorySegment output) {
        check(intCall(plannerRegistryContains, registry, id, output));
    }

    public void plannerRegistryGetCount(MemorySegment registry, MemorySegment output) {
        check(intCall(plannerRegistryGetCount, registry, output));
    }

    public MemorySegment queryObserverCreate(MemorySegment settings, Arena arena) {
        return outputHandle(queryObserverCreate, "query observer", arena, settings);
    }

    public void queryObserverDestroy(MemorySegment handle) {
        voidCall(queryObserverDestroy, handle);
    }

    public MemorySegment pipelineCreate(MemorySegment planner, MemorySegment query, Arena arena) {
        return outputHandle(pipelineCreate, "compiled pipeline", arena, planner, query);
    }

    public void pipelineDestroy(MemorySegment handle) {
        voidCall(pipelineDestroy, handle);
    }

    public MemorySegment pipelineFindPath(
            MemorySegment pipeline, MemorySegment volume, MemorySegment start, MemorySegment goal, Arena arena) {
        return NativeCallbackOwner.invoke(
                () -> outputHandle(pipelineFindPath, "pipeline path", arena, pipeline, volume, start, goal));
    }

    public MemorySegment eventsCreate(long capacity, Arena arena) {
        return outputHandle(eventsCreate, "events", arena, capacity);
    }

    public void eventsDestroy(MemorySegment stream) {
        voidCall(eventsDestroy, stream);
    }

    public void eventsDrain(MemorySegment stream, MemorySegment data, long capacity, MemorySegment count) {
        check(intCall(eventsDrain, stream, data, capacity, count));
    }

    public void eventsGetStats(MemorySegment stream, MemorySegment stats) {
        check(intCall(eventsGetStats, stream, stats));
    }

    public MemorySegment plannerRegistryCreateWithEvents(MemorySegment events, Arena arena) {
        return outputHandle(plannerRegistryCreateWithEvents, "planner registry", arena, events);
    }

    public MemorySegment chunkRead(MemorySegment a0, MemorySegment a1, Arena arena) {
        return outputHandle(chunkRead, "archive resource", arena, a0, a1);
    }

    public void chunkWrite(MemorySegment a0, MemorySegment a1) {
        check(intCall(chunkWrite, a0, a1));
    }

    public void chunkGetInfo(MemorySegment a0, MemorySegment a1) {
        check(intCall(chunkGetInfo, a0, a1));
    }

    public MemorySegment chunkGetVolume(MemorySegment a0, long a1, Arena arena) {
        return outputHandle(chunkGetVolume, "archive resource", arena, a0, a1);
    }

    public void chunkAddVolume(MemorySegment a0, MemorySegment a1) {
        check(intCall(chunkAddVolume, a0, a1));
    }

    public void chunkClearVolumes(MemorySegment a0) {
        check(intCall(chunkClearVolumes, a0));
    }

    public void chunkSetBoundaries(MemorySegment a0, MemorySegment a1, long a2) {
        check(intCall(chunkSetBoundaries, a0, a1, a2));
    }

    public void chunkGetBoundary(MemorySegment a0, long a1, MemorySegment a2, MemorySegment a3, long a4) {
        check(intCall(chunkGetBoundary, a0, a1, a2, a3, a4));
    }

    public void chunkReplaceOccupied(MemorySegment a0, MemorySegment a1, MemorySegment a2, long a3, MemorySegment a4) {
        check(intCall(chunkReplaceOccupied, a0, a1, a2, a3, a4));
    }

    public MemorySegment worldArchiveCreate(Arena arena) {
        return outputHandle(worldArchiveCreate, "archive resource", arena);
    }

    public void worldArchiveDestroy(MemorySegment a0) {
        voidCall(worldArchiveDestroy, a0);
    }

    public MemorySegment worldArchiveRead(MemorySegment a0, MemorySegment a1, Arena arena) {
        return outputHandle(worldArchiveRead, "archive resource", arena, a0, a1);
    }

    public void worldArchiveWrite(MemorySegment a0, MemorySegment a1) {
        check(intCall(worldArchiveWrite, a0, a1));
    }

    public void worldArchiveAddChunk(MemorySegment a0, MemorySegment a1) {
        check(intCall(worldArchiveAddChunk, a0, a1));
    }

    public void worldArchivePrepare(
            MemorySegment a0, MemorySegment a1, long a2, MemorySegment a3, int a4, MemorySegment a5) {
        check(intCall(worldArchivePrepare, a0, a1, a2, a3, a4, a5));
    }

    public void worldArchiveAddDelta(MemorySegment a0, MemorySegment a1) {
        check(intCall(worldArchiveAddDelta, a0, a1));
    }

    public void worldArchiveApplyDeltas(MemorySegment a0, MemorySegment a1) {
        check(intCall(worldArchiveApplyDeltas, a0, a1));
    }

    public void worldArchiveInstall(MemorySegment a0, MemorySegment a1) {
        check(intCall(worldArchiveInstall, a0, a1));
    }

    public void worldArchiveClear(MemorySegment a0) {
        check(intCall(worldArchiveClear, a0));
    }

    public void worldArchiveGetInfo(MemorySegment a0, MemorySegment a1) {
        check(intCall(worldArchiveGetInfo, a0, a1));
    }

    public void worldArchiveGetChunk(MemorySegment a0, long a1, MemorySegment a2) {
        check(intCall(worldArchiveGetChunk, a0, a1, a2));
    }

    public void worldArchiveGetDelta(MemorySegment a0, long a1, MemorySegment a2, MemorySegment a3, long a4) {
        check(intCall(worldArchiveGetDelta, a0, a1, a2, a3, a4));
    }

    public MemorySegment streamingRoute(MemorySegment a0, MemorySegment a1, MemorySegment a2, Arena arena) {
        return outputHandle(streamingRoute, "coarse topology", arena, a0, a1, a2);
    }

    public MemorySegment connectivityCreate(Arena arena) {
        return outputHandle(connectivityCreate, "coarse topology", arena);
    }

    public void connectivityDestroy(MemorySegment a0) {
        voidCall(connectivityDestroy, a0);
    }

    public void connectivityRebuild(MemorySegment a0, MemorySegment a1) {
        check(intCall(connectivityRebuild, a0, a1));
    }

    public void connectivityClear(MemorySegment a0) {
        check(intCall(connectivityClear, a0));
    }

    public void connectivityGetInfo(MemorySegment a0, MemorySegment a1) {
        check(intCall(connectivityGetInfo, a0, a1));
    }

    public void connectivityCopyNodes(MemorySegment a0, long a1, long a2, MemorySegment a3) {
        check(intCall(connectivityCopyNodes, a0, a1, a2, a3));
    }

    public void connectivityCopyPortals(MemorySegment a0, long a1, long a2, MemorySegment a3) {
        check(intCall(connectivityCopyPortals, a0, a1, a2, a3));
    }

    public MemorySegment connectivityRouteNodes(MemorySegment a0, long a1, long a2, Arena arena) {
        return outputHandle(connectivityRouteNodes, "coarse topology", arena, a0, a1, a2);
    }

    public MemorySegment connectivityRoutePoints(MemorySegment a0, MemorySegment a1, MemorySegment a2, Arena arena) {
        return outputHandle(connectivityRoutePoints, "coarse topology", arena, a0, a1, a2);
    }

    public void coarseRouteDestroy(MemorySegment a0) {
        voidCall(coarseRouteDestroy, a0);
    }

    public void coarseRouteGetInfo(MemorySegment a0, MemorySegment a1) {
        check(intCall(coarseRouteGetInfo, a0, a1));
    }

    public void coarseRouteCopyNodes(MemorySegment a0, long a1, long a2, MemorySegment a3) {
        check(intCall(coarseRouteCopyNodes, a0, a1, a2, a3));
    }

    public void coarseRouteCopyPortals(MemorySegment a0, long a1, long a2, MemorySegment a3) {
        check(intCall(coarseRouteCopyPortals, a0, a1, a2, a3));
    }

    public MemorySegment chunkCreate(MemorySegment volumes, long count, Arena arena) {
        return outputHandle(chunkCreate, "chunk", arena, volumes, count);
    }

    public void chunkDestroy(MemorySegment chunk) {
        voidCall(chunkDestroy, chunk);
    }

    public void chunkLoadComplete(MemorySegment request, MemorySegment chunk) {
        check(intCall(chunkLoadComplete, request, chunk));
    }

    public MemorySegment streamingCreate(MemorySegment settings, Arena arena) {
        return outputHandle(streamingCreate, "streaming", arena, settings);
    }

    public void streamingDestroy(MemorySegment stream) {
        voidCall(streamingDestroy, stream);
    }

    public void streamingRegisterChunk(MemorySegment stream, MemorySegment settings) {
        check(intCall(streamingRegisterChunk, stream, settings));
    }

    public void streamingUnregisterChunk(MemorySegment stream, long id) {
        check(intCall(streamingUnregisterChunk, stream, id));
    }

    public long streamingAddInvoker(MemorySegment stream, MemorySegment invoker, Arena arena) {
        return invokerId(streamingAddInvoker, stream, invoker, arena);
    }

    public void streamingUpdateInvoker(MemorySegment stream, MemorySegment invoker) {
        check(intCall(streamingUpdateInvoker, stream, invoker));
    }

    public void streamingRemoveInvoker(MemorySegment stream, long id) {
        check(intCall(streamingRemoveInvoker, stream, id));
    }

    public void streamingUpdate(MemorySegment stream) {
        NativeCallbackOwner.invokeChecked(() -> {
            check(intCall(streamingUpdate, stream));
            return null;
        });
    }

    public void streamingClear(MemorySegment stream) {
        check(intCall(streamingClear, stream));
    }

    public void streamingGetStats(MemorySegment stream, MemorySegment output) {
        check(intCall(streamingGetStats, stream, output));
    }

    public void streamingLoadedChunks(MemorySegment stream, MemorySegment output, long capacity, MemorySegment count) {
        check(intCall(streamingLoadedChunks, stream, output, capacity, count));
    }

    public MemorySegment streamingCaptureSnapshot(MemorySegment stream, Arena arena) {
        return outputHandle(streamingCaptureSnapshot, "streaming snapshot", arena, stream);
    }

    public MemorySegment pathCreateData(MemorySegment data, Arena arena) {
        return outputHandle(pathCreateData, "complete path", arena, data);
    }

    public MemorySegment pathCaptureData(MemorySegment path, MemorySegment data, Arena arena) {
        return outputHandle(pathCaptureData, "path data", arena, path, data);
    }

    public void pathDataDestroy(MemorySegment owner) {
        voidCall(pathDataDestroy, owner);
    }

    public void pathWriteResult(MemorySegment path, MemorySegment request) {
        check(intCall(pathWriteResult, path, request));
    }

    public void plannerRegistryClear(MemorySegment registry) {
        check(intCall(plannerRegistryClear, registry));
    }

    public MemorySegment providerCreate(MemorySegment settings, Arena arena) {
        return outputHandle(providerCreate, "provider", arena, settings);
    }

    public void providerDestroy(MemorySegment handle) {
        voidCall(providerDestroy, handle);
    }

    public MemorySegment providerFindPath(MemorySegment handle, MemorySegment query, Arena arena) {
        return NativeCallbackOwner.invoke(() -> outputHandle(providerFindPath, "path", arena, handle, query));
    }

    public void engineAddProvider(MemorySegment engine, MemorySegment provider, MemorySegment output) {
        NativeCallbackOwner.invoke(() -> {
            check(intCall(engineAddProvider, engine, provider, output));
            return null;
        });
    }

    public MemorySegment motionModelCustom(MemorySegment a0, Arena arena) {
        return outputHandle(motionModelCustom, "motion model", arena, a0);
    }

    public void motionModelDestroy(MemorySegment a0) {
        voidCall(motionModelDestroy, a0);
    }

    public void drivenStep(MemorySegment input, float dt, MemorySegment output) {
        NativeCallbackOwner.invoke(() -> {
            check(intCall(drivenStep, input, dt, output));
            return null;
        });
    }

    public void drivenSchedule(
            MemorySegment input, MemorySegment settings, MemorySegment points, long capacity, MemorySegment output) {
        NativeCallbackOwner.invoke(() -> {
            check(intCall(drivenSchedule, input, settings, points, capacity, output));
            return null;
        });
    }

    public void drivenReservedStep(
            MemorySegment input, MemorySegment table, MemorySegment body, float dt, MemorySegment output) {
        NativeCallbackOwner.invoke(() -> {
            check(intCall(drivenReservedStep, input, table, body, dt, output));
            return null;
        });
    }

    public void engineDrivenStep(
            MemorySegment engine,
            MemorySegment agent,
            MemorySegment input,
            float dt,
            MemorySegment frame,
            MemorySegment movement) {
        NativeCallbackOwner.invoke(() -> {
            check(intCall(engineDrivenStep, engine, agent, input, dt, frame, movement));
            return null;
        });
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
            check(intCall(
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
            check(intCall(actionTrajectoryAdvance, curve, elapsed, dt, state, next));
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
            check(intCall(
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
        check(intCall(actionTrajectoryCustom, callbacks, output));
    }

    public void actionTrajectoryCreate(
            MemorySegment action,
            MemorySegment guide,
            long maximumGuidePoints,
            MemorySegment output,
            MemorySegment duration) {
        check(intCall(actionTrajectoryCreate, action, guide, maximumGuidePoints, output, duration));
    }

    public void actionTrajectoryDestroy(MemorySegment trajectory) {
        voidCall(actionTrajectoryDestroy, trajectory);
    }

    public void actionTrajectorySample(MemorySegment trajectory, float seconds, MemorySegment output) {
        NativeCallbackOwner.invoke(() -> {
            check(intCall(actionTrajectorySample, trajectory, seconds, output));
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
            check(intCall(engineDrivenSchedule, engine, agent, input, settings, points, capacity, output));
            return null;
        });
    }

    public void drivenRecover(
            MemorySegment table, MemorySegment agents, long count, MemorySegment settings, MemorySegment output) {
        NativeCallbackOwner.invoke(() -> {
            check(intCall(drivenRecover, table, agents, count, settings, output));
            return null;
        });
    }

    public void motionModelDrive(
            MemorySegment model,
            MemorySegment config,
            MemorySegment environment,
            MemorySegment state,
            MemorySegment previous,
            MemorySegment desired,
            float dt,
            MemorySegment result) {
        NativeCallbackOwner.invoke(() -> {
            check(intCall(motionModelDrive, model, config, environment, state, previous, desired, dt, result));
            return null;
        });
    }

    public void motionModelStep(
            MemorySegment a0, MemorySegment a1, MemorySegment a2, MemorySegment a3, float a4, MemorySegment a5) {
        NativeCallbackOwner.invoke(() -> {
            check(intCall(motionModelStep, a0, a1, a2, a3, a4, a5));
            return null;
        });
    }

    public MemorySegment motionModelRegistryCreate(Arena arena) {
        return outputHandle(motionModelRegistryCreate, "motion model", arena);
    }

    public void motionModelRegistryDestroy(MemorySegment a0) {
        voidCall(motionModelRegistryDestroy, a0);
    }

    public void motionModelRegistryRegister(MemorySegment a0, long a1, MemorySegment a2) {
        check(intCall(motionModelRegistryRegister, a0, a1, a2));
    }

    public int motionModelRegistryUnregister(MemorySegment a0, long a1) {
        return intCall(motionModelRegistryUnregister, a0, a1);
    }

    public int motionModelRegistryResolve(MemorySegment a0, long a1, MemorySegment a2) {
        return intCall(motionModelRegistryResolve, a0, a1, a2);
    }

    public void motionModelRegistryCopyIds(MemorySegment a0, MemorySegment a1, long a2, MemorySegment a3) {
        check(intCall(motionModelRegistryCopyIds, a0, a1, a2, a3));
    }

    public void motionModelRegistryClear(MemorySegment a0) {
        check(intCall(motionModelRegistryClear, a0));
    }

    public MemorySegment smoothingStrategyCreate(MemorySegment settings, Arena arena) {
        return outputHandle(smoothingStrategyCreate, "smoothing strategy", arena, settings);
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
        return outputHandle(
                trajectoryCreateCustom, "custom trajectory", arena, path, volume, fitting, smoothing, strategy);
    }

    public void movementSetTrajectoryCustom(
            MemorySegment controller,
            MemorySegment path,
            MemorySegment volume,
            MemorySegment fitting,
            MemorySegment smoothing,
            MemorySegment strategy) {
        check(intCall(movementSetTrajectoryCustom, controller, path, volume, fitting, smoothing, strategy));
    }

    public MemorySegment queryPolicyCreate(MemorySegment settings, Arena arena) {
        return outputHandle(queryPolicyCreate, "query policy", arena, settings);
    }

    public void queryPolicyDestroy(MemorySegment policy) {
        voidCall(queryPolicyDestroy, policy);
    }

    public void queryCapabilities(long domain, MemorySegment output) {
        check(intCall(queryCapabilities, domain, output));
    }

    public void engineQueryCapabilities(MemorySegment engine, MemorySegment region, MemorySegment output) {
        check(intCall(engineQueryCapabilities, engine, region, output));
    }

    public MemorySegment volumeInspect(MemorySegment volume, MemorySegment settings, Arena arena) {
        return outputHandle(volumeInspect, "volume inspection", arena, volume, settings);
    }

    public MemorySegment groundInspect(MemorySegment ground, MemorySegment settings, Arena arena) {
        return outputHandle(groundInspect, "ground inspection", arena, ground, settings);
    }

    public MemorySegment engineInspect(
            MemorySegment engine, MemorySegment region, MemorySegment settings, Arena arena) {
        return outputHandle(engineInspect, "region inspection", arena, engine, region, settings);
    }

    public void inspectionDestroy(MemorySegment snapshot) {
        voidCall(inspectionDestroy, snapshot);
    }

    public void inspectionInfo(MemorySegment snapshot, MemorySegment output) {
        check(intCall(inspectionGetInfo, snapshot, output));
    }

    public void inspectionPrimitive(MemorySegment snapshot, long index, MemorySegment output) {
        check(intCall(inspectionGetPrimitive, snapshot, index, output));
    }

    public MemorySegment groundCaptureDebug(MemorySegment ground, Arena arena) {
        return outputHandle(groundCaptureDebug, "ground debug snapshot", arena, ground);
    }

    public void groundDebugDestroy(MemorySegment snapshot) {
        voidCall(groundDebugDestroy, snapshot);
    }

    public void groundDebugInfo(MemorySegment snapshot, MemorySegment output) {
        check(intCall(groundDebugGetInfo, snapshot, output));
    }

    public void groundDebugTile(MemorySegment snapshot, long index, MemorySegment output) {
        check(intCall(groundDebugGetTile, snapshot, index, output));
    }

    public void groundDebugPolygon(MemorySegment snapshot, long index, MemorySegment output) {
        check(intCall(groundDebugGetPolygon, snapshot, index, output));
    }

    public void groundDebugLink(MemorySegment snapshot, long index, MemorySegment output) {
        check(intCall(groundDebugGetLink, snapshot, index, output));
    }

    public MemorySegment engineCreate(MemorySegment config, Arena arena) {
        return outputHandle(engineCreate, "navigation engine", arena, config);
    }

    public void engineDestroy(MemorySegment engine) {
        voidCall(engineDestroy, engine);
    }

    public void engineAddVolume(MemorySegment engine, MemorySegment volume, MemorySegment outputRegion) {
        check(intCall(engineAddVolume, engine, volume, outputRegion));
    }

    public void engineBuildVolume(
            MemorySegment engine,
            MemorySegment triangles,
            long triangleCount,
            MemorySegment settings,
            MemorySegment outputRegion) {
        check(intCall(engineBuildVolume, engine, triangles, triangleCount, settings, outputRegion));
    }

    public void engineBuildSurface(
            MemorySegment engine,
            MemorySegment triangles,
            long triangleCount,
            MemorySegment settings,
            MemorySegment outputRegion) {
        check(intCall(engineBuildSurface, engine, triangles, triangleCount, settings, outputRegion));
    }

    public void engineBuildGround(
            MemorySegment engine,
            MemorySegment triangles,
            long triangleCount,
            MemorySegment bounds,
            MemorySegment settings,
            MemorySegment outputRegion) {
        check(intCall(engineBuildGround, engine, triangles, triangleCount, bounds, settings, outputRegion));
    }

    public void engineBuildGroundStream(
            MemorySegment engine,
            MemorySegment triangles,
            long triangleCount,
            MemorySegment bounds,
            MemorySegment groundSettings,
            MemorySegment streamingSettings,
            MemorySegment outputRegion,
            MemorySegment outputUpdate) {
        check(intCall(
                engineBuildGroundStream,
                engine,
                triangles,
                triangleCount,
                bounds,
                groundSettings,
                streamingSettings,
                outputRegion,
                outputUpdate));
    }

    public void engineSynchronizeGroundStream(
            MemorySegment engine,
            MemorySegment region,
            MemorySegment triangles,
            long triangleCount,
            MemorySegment bounds,
            MemorySegment groundSettings,
            MemorySegment streamingSettings,
            MemorySegment outputUpdate) {
        check(intCall(
                engineSynchronizeGroundStream,
                engine,
                region,
                triangles,
                triangleCount,
                bounds,
                groundSettings,
                streamingSettings,
                outputUpdate));
    }

    public void engineGetGroundStreamState(MemorySegment engine, MemorySegment region, MemorySegment output) {
        check(intCall(engineGetGroundStreamState, engine, region, output));
    }

    public void engineRemoveRegion(MemorySegment engine, MemorySegment region) {
        check(intCall(engineRemoveRegion, engine, region));
    }

    public void engineConnectRegions(MemorySegment engine, MemorySegment connection, MemorySegment outputLink) {
        check(intCall(engineConnectRegions, engine, connection, outputLink));
    }

    public void engineBuildGroundLod(
            MemorySegment engine,
            MemorySegment triangles,
            long triangleCount,
            MemorySegment bounds,
            MemorySegment levels,
            long levelCount,
            MemorySegment result) {
        check(intCall(engineBuildGroundLod, engine, triangles, triangleCount, bounds, levels, levelCount, result));
    }

    public void engineConnectGuidedRegions(
            MemorySegment engine,
            MemorySegment connection,
            MemorySegment collision,
            float radius,
            MemorySegment outputLink) {
        check(intCall(engineConnectGuidedRegions, engine, connection, collision, radius, outputLink));
    }

    public void engineAgentCreate(
            MemorySegment engine, MemorySegment agent, MemorySegment movement, MemorySegment outputAgent) {
        check(intCall(engineAgentCreate, engine, agent, movement, outputAgent));
    }

    public void engineAgentDestroy(MemorySegment engine, MemorySegment agent) {
        check(intCall(engineAgentDestroy, engine, agent));
    }

    public void engineNavigate(
            MemorySegment engine,
            MemorySegment agent,
            MemorySegment currentPosition,
            MemorySegment destination,
            MemorySegment outputStart) {
        check(intCall(engineNavigate, engine, agent, currentPosition, destination, outputStart));
    }

    public void engineCancel(MemorySegment engine, MemorySegment agent) {
        check(intCall(engineCancel, engine, agent));
    }

    public void engineUpdate(
            MemorySegment engine,
            MemorySegment agent,
            MemorySegment state,
            float deltaTime,
            MemorySegment outputFrame) {
        check(intCall(engineUpdate, engine, agent, state, deltaTime, outputFrame));
    }

    public MemorySegment engineCapturePlayback(MemorySegment engine, MemorySegment agent, Arena arena) {
        return NativeCallbackOwner.invoke(
                () -> outputHandle(engineCapturePlayback, "navigation playback", arena, engine, agent));
    }

    public void reservationsComparePrepared(
            MemorySegment table,
            MemorySegment agents,
            long count,
            MemorySegment policy,
            MemorySegment traffic,
            MemorySegment recovery,
            MemorySegment current,
            MemorySegment candidate,
            MemorySegment info) {
        NativeCallbackOwner.invoke(() -> {
            check(intCall(
                    reservationsComparePrepared,
                    table,
                    agents,
                    count,
                    policy,
                    traffic,
                    recovery,
                    current,
                    candidate,
                    info));
            return null;
        });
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
        check(intCall(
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
        check(intCall(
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
        check(intCall(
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
        check(intCall(
                engineRecoverPlayback, engine, table, observations, count, predictors, contexts, settings, output));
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
        check(intCall(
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

    public void domainRoutesCreate(MemorySegment settings, int flow, MemorySegment output) {
        check(intCall(domainRoutesCreate, settings, flow, output));
    }

    public void domainRoutesDestroy(MemorySegment value) {
        voidCall(domainRoutesDestroy, value);
    }

    public void domainRoutesClear(MemorySegment value) {
        check(intCall(domainRoutesClear, value));
    }

    public void domainRoutesInfo(MemorySegment value, MemorySegment info) {
        check(intCall(domainRoutesInfo, value, info));
    }

    public void engineSetDomainRoutes(MemorySegment engine, MemorySegment agent, MemorySegment routes) {
        check(intCall(engineSetDomainRoutes, engine, agent, routes));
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
        check(intCall(engineUpdateAction, engine, agent, execution, request, observed, proposed, dt, output));
    }

    public void reservationsCatalog(
            boolean preview,
            MemorySegment table,
            MemorySegment agents,
            long count,
            MemorySegment settings,
            MemorySegment output) {
        check(intCall(
                preview ? reservationsPreviewCatalog : reservationsPublishCatalog,
                table,
                agents,
                count,
                settings,
                output));
    }

    public void engineReservationCatalog(
            MemorySegment engine,
            MemorySegment table,
            MemorySegment observations,
            long count,
            MemorySegment destinations,
            MemorySegment routes,
            MemorySegment recovery,
            MemorySegment output,
            MemorySegment callbacks,
            MemorySegment contexts) {
        if (destinations.equals(MemorySegment.NULL))
            check(intCall(
                    engineReplanCatalog,
                    engine,
                    table,
                    observations,
                    count,
                    routes,
                    recovery,
                    output,
                    callbacks,
                    contexts));
        else
            check(intCall(
                    engineNavigateCatalog,
                    engine,
                    table,
                    observations,
                    count,
                    destinations,
                    routes,
                    recovery,
                    output,
                    callbacks,
                    contexts));
    }

    public void reservationsPreviewCbs(
            MemorySegment table, MemorySegment agents, long count, MemorySegment settings, MemorySegment output) {
        check(intCall(reservationsPreviewCbs, table, agents, count, settings, output));
    }

    public void reservationsPublishPrepared(
            MemorySegment table, MemorySegment agents, long count, MemorySegment settings, MemorySegment output) {
        check(intCall(reservationsPublishPrepared, table, agents, count, settings, output));
    }

    public void playbackDestroy(MemorySegment playback) {
        voidCall(playbackDestroy, playback);
    }

    public void playbackUpdate(MemorySegment playback, MemorySegment state, float dt, MemorySegment frame) {
        NativeCallbackOwner.invoke(() -> {
            check(intCall(playbackUpdate, playback, state, dt, frame));
            return null;
        });
    }

    public void playbackStatus(MemorySegment playback, MemorySegment frame) {
        check(intCall(playbackStatus, playback, frame));
    }

    public MemorySegment playbackCaptureAction(MemorySegment playback, Arena arena) {
        MemorySegment output = arena.allocate(ADDRESS);
        int status = intCall(playbackCaptureAction, playback, output);
        if (status == NativeStatus.NOT_READY.nativeValue()) return MemorySegment.NULL;
        check(status);
        return output.get(ADDRESS, 0);
    }

    public void playbackCompleteAction(MemorySegment playback, long execution, long request, int outcome) {
        check(intCall(playbackCompleteAction, playback, execution, request, outcome));
    }

    public MemorySegment playbackMotionPlan(MemorySegment playback, Arena arena) {
        return outputHandle(playbackMotionPlan, "playback motion plan", arena, playback);
    }

    public void engineStatus(MemorySegment engine, MemorySegment agent, MemorySegment outputFrame) {
        check(intCall(engineGetStatus, engine, agent, outputFrame));
    }

    public MemorySegment engineRoute(MemorySegment engine, MemorySegment agent, Arena arena) {
        return outputHandle(engineGetRoute, "navigation engine route", arena, engine, agent);
    }

    public MemorySegment engineMotionPlan(MemorySegment engine, MemorySegment agent, Arena arena) {
        return outputHandle(engineGetMotionPlan, "active motion plan", arena, engine, agent);
    }

    public void motionPlanDestroy(MemorySegment plan) {
        voidCall(motionPlanDestroy, plan);
    }

    public void motionPlanInfo(MemorySegment plan, MemorySegment status, MemorySegment curve) {
        check(intCall(motionPlanGetInfo, plan, status, curve));
    }

    public void motionPlanDiagnostics(MemorySegment plan, MemorySegment output) {
        check(intCall(motionPlanGetDiagnostics, plan, output));
    }

    public long motionPlanSegmentCount(MemorySegment plan, Arena arena) {
        return readCount(motionPlanGetSegmentCount, plan, arena);
    }

    public long pathCorridorCount(MemorySegment path, Arena arena) {
        return readCount(pathGetCorridorCount, path, arena);
    }

    private long readCount(MethodHandle getter, MemorySegment resource, Arena arena) {
        MemorySegment count = arena.allocate(JAVA_LONG);
        check(intCall(getter, resource, count));
        return count.get(JAVA_LONG, 0);
    }

    public MemorySegment motionPlanSegment(MemorySegment plan, long index, MemorySegment info, Arena arena) {
        return outputHandle(motionPlanGetSegment, "motion segment", arena, plan, index, info);
    }

    public MemorySegment pathCaptureCorridor(MemorySegment path, long index, Arena arena) {
        return outputHandle(pathCaptureCorridor, "selected corridor", arena, path, index);
    }

    public void corridorDestroy(MemorySegment corridor) {
        voidCall(corridorDestroy, corridor);
    }

    public void corridorInfo(MemorySegment corridor, MemorySegment info) {
        check(intCall(corridorGetInfo, corridor, info));
    }

    public void corridorCopyVertices(MemorySegment corridor, long first, long count, MemorySegment output) {
        check(intCall(corridorCopyVertices, corridor, first, count, output));
    }

    public void corridorCopyTriangles(MemorySegment corridor, long first, long count, MemorySegment output) {
        check(intCall(corridorCopyTriangles, corridor, first, count, output));
    }

    public void corridorCopyCells(MemorySegment corridor, long first, long count, MemorySegment output) {
        check(intCall(corridorCopyCells, corridor, first, count, output));
    }

    public void engineRegisterExternalAction(MemorySegment engine, int target, long identity, MemorySegment policy) {
        check(intCall(engineRegisterExternalAction, engine, target, identity, policy));
    }

    public void engineUnregisterExternalAction(MemorySegment engine, int target, long identity) {
        check(intCall(engineUnregisterExternalAction, engine, target, identity));
    }

    public MemorySegment engineCapturePendingAction(MemorySegment engine, MemorySegment agent, Arena arena) {
        MemorySegment output = arena.allocate(ADDRESS);
        int status = intCall(engineCapturePendingAction, engine, agent, output);
        if (status == NativeStatus.NOT_READY.nativeValue()) return MemorySegment.NULL;
        check(status);
        return output.get(ADDRESS, 0);
    }

    public void actionDestroy(MemorySegment action) {
        voidCall(actionDestroy, action);
    }

    public void actionInfo(MemorySegment action, MemorySegment info, MemorySegment traversal) {
        check(intCall(actionGetInfo, action, info, traversal));
    }

    public void actionCopyGuidePoints(MemorySegment action, long first, long count, MemorySegment output) {
        check(intCall(actionCopyGuidePoints, action, first, count, output));
    }

    public void engineCompleteAction(
            MemorySegment engine, MemorySegment agent, long execution, long request, int outcome) {
        check(intCall(engineCompleteAction, engine, agent, execution, request, outcome));
    }

    public boolean motionPlanDeparture(MemorySegment plan, long index, MemorySegment output) {
        int status = intCall(motionPlanGetDeparture, plan, index, output);
        if (status == NativeStatus.NOT_READY.nativeValue()) {
            return false;
        }
        check(status);
        return true;
    }

    public void motionPlanDepartureGuidePoint(MemorySegment plan, long segment, long point, MemorySegment output) {
        check(intCall(motionPlanGetDepartureGuidePoint, plan, segment, point, output));
    }

    public void motionPlanSample(MemorySegment plan, float distance, MemorySegment output) {
        check(intCall(motionPlanSample, plan, distance, output));
    }

    public MemorySegment motionPlanPath(MemorySegment plan, Arena arena) {
        return outputHandle(motionPlanGetPath, "motion plan source path", arena, plan);
    }

    public MemorySegment engineGroundDebug(MemorySegment engine, MemorySegment region, Arena arena) {
        return outputHandle(engineCaptureGroundDebug, "navigation engine ground debug snapshot", arena, engine, region);
    }

    public void engineGroundInfo(MemorySegment engine, MemorySegment region, MemorySegment outputInfo) {
        check(intCall(engineGetGroundInfo, engine, region, outputInfo));
    }

    public void engineNavigateQuery(
            MemorySegment engine, MemorySegment agent, MemorySegment query, MemorySegment outputStart) {
        check(intCall(engineNavigateQuery, engine, agent, query, outputStart));
    }

    public MemorySegment engineNavigateAsync(
            MemorySegment engine,
            MemorySegment agent,
            MemorySegment currentPosition,
            MemorySegment destination,
            Arena arena) {
        return outputHandle(engineNavigateAsync, "Engine request", arena, engine, agent, currentPosition, destination);
    }

    public void engineNavigateThrough(
            MemorySegment engine,
            MemorySegment agent,
            MemorySegment currentPosition,
            MemorySegment destinations,
            long destinationCount,
            MemorySegment outputStart) {
        check(intCall(
                engineNavigateThrough, engine, agent, currentPosition, destinations, destinationCount, outputStart));
    }

    public void engineAppendDestination(MemorySegment engine, MemorySegment agent, MemorySegment destination) {
        check(intCall(engineAppendDestination, engine, agent, destination));
    }

    public void engineRequestDestroy(MemorySegment request) {
        voidCall(engineRequestDestroy, request);
    }

    public long engineRequestId(MemorySegment request) {
        return longCall(engineRequestId, request);
    }

    public int engineRequestState(MemorySegment request) {
        return intCall(engineRequestState, request);
    }

    public int engineRequestCancel(MemorySegment request) {
        return intCall(engineRequestCancel, request);
    }

    public int engineRequestWait(MemorySegment request, long timeoutMilliseconds) {
        return intCall(engineRequestWait, request, timeoutMilliseconds);
    }

    public void engineRequestResult(MemorySegment request, MemorySegment outputStart) {
        check(intCall(engineRequestGetResult, request, outputStart));
    }

    public void engineNotifyChanged(MemorySegment engine, MemorySegment changedBounds) {
        check(intCall(engineNotifyChanged, engine, changedBounds));
    }

    public void engineRuntimeStats(MemorySegment engine, MemorySegment outputStats) {
        check(intCall(engineGetRuntimeStats, engine, outputStats));
    }

    public int engineObserveTemporaryObstacle(
            MemorySegment engine, MemorySegment observation, MemorySegment outputState) {
        int status = intCall(engineObserveTemporaryObstacle, engine, observation, outputState);
        check(status);
        return outputState.get(JAVA_INT, 0);
    }

    public void engineRemoveTemporaryObstacle(MemorySegment engine, long obstacleId) {
        check(intCall(engineRemoveTemporaryObstacle, engine, obstacleId));
    }

    public void check(int statusValue) {
        if (statusValue == NativeStatus.SUCCESS.nativeValue()) {
            return;
        }
        NativeStatus status = NativeStatus.fromNative(statusValue);
        String message = "native call failed with " + status;
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment error = NativeStructures.structure(arena, NativeAbi.Size.ERROR_INFO);
            if (intCall(getLastError, error) == NativeStatus.SUCCESS.nativeValue()) {
                String nativeMessage = error.asSlice(NativeAbi.ErrorInfo.MESSAGE, NativeAbi.ErrorInfo.MESSAGE_SIZE)
                        .getString(0);
                if (!nativeMessage.isBlank()) {
                    message = nativeMessage;
                }
            }
        }
        throw new NativeException(status, message);
    }

    private long invokerId(MethodHandle method, MemorySegment stream, MemorySegment invoker, Arena arena) {
        var output = arena.allocate(JAVA_LONG);
        check(intCall(method, stream, invoker, output));
        return output.get(JAVA_LONG, 0);
    }

    private MemorySegment outputHandle(MethodHandle method, String kind, Arena arena, Object... arguments) {
        MemorySegment output = arena.allocate(ADDRESS);
        Object[] callArguments = new Object[arguments.length + 1];
        System.arraycopy(arguments, 0, callArguments, 0, arguments.length);
        callArguments[arguments.length] = output;
        check(intCall(method, callArguments));
        return requireHandle(output.get(ADDRESS, 0), kind);
    }

    private static MemorySegment requireHandle(MemorySegment handle, String kind) {
        if (handle.address() == 0L) {
            throw new IllegalStateException("native call returned a null " + kind + " handle");
        }
        return handle;
    }

    @SuppressWarnings("restricted")
    private static MethodHandle bind(Linker linker, SymbolLookup symbols, String name, FunctionDescriptor descriptor) {
        MemorySegment symbol =
                symbols.find(name).orElseThrow(() -> new UnsatisfiedLinkError("missing native symbol: " + name));
        return linker.downcallHandle(symbol, descriptor);
    }

    @SuppressWarnings("restricted")
    private static MethodHandle bind(
            Linker linker, MemorySegment dispatch, long offset, FunctionDescriptor descriptor) {
        MemorySegment function = dispatch.get(ADDRESS, offset);
        if (function.address() == 0L) {
            throw new UnsatisfiedLinkError("native ABI dispatch function is missing at offset " + offset);
        }
        return linker.downcallHandle(function, descriptor);
    }

    private static FunctionDescriptor ofInt(MemoryLayout... arguments) {
        return FunctionDescriptor.of(JAVA_INT, arguments);
    }

    private static FunctionDescriptor ofLong(MemoryLayout... arguments) {
        return FunctionDescriptor.of(JAVA_LONG, arguments);
    }

    private static FunctionDescriptor ofVoid(MemoryLayout... arguments) {
        return FunctionDescriptor.ofVoid(arguments);
    }

    private static int intCall(MethodHandle method, Object... arguments) {
        return (int) invoke(method, arguments);
    }

    private static long longCall(MethodHandle method, Object... arguments) {
        return (long) invoke(method, arguments);
    }

    private static void voidCall(MethodHandle method, Object... arguments) {
        invoke(method, arguments);
    }

    private static Object invoke(MethodHandle method, Object... arguments) {
        try {
            return method.invokeWithArguments(arguments);
        } catch (Throwable throwable) {
            if (throwable instanceof Error error) {
                throw error;
            }
            if (throwable instanceof RuntimeException exception) {
                throw exception;
            }
            throw new IllegalStateException("native invocation failed", throwable);
        }
    }

    private static long capabilityMask(NativeVersion.Capability capability) {
        return switch (capability) {
            case VOLUME_QUERY -> 1L << 0;
            case CLEARANCE -> 1L << 1;
            case KINEMATIC_QUERY -> 1L << 2;
            case SNAPSHOTS -> 1L << 3;
            case ASYNC_QUERIES -> 1L << 4;
            case TRAJECTORIES -> 1L << 5;
            case MOVEMENT -> 1L << 6;
            case DIAGNOSTICS -> 1L << 7;
            case VERSIONED_DISPATCH -> 1L << 8;
            case GROUND_NAVIGATION -> 1L << 9;
            case GROUND_DEBUG -> 1L << 10;
            case ENGINE -> 1L << 11;
            case GROUND_STREAMING -> 1L << 12;
            case AVOIDANCE -> 1L << 13;
        };
    }
}
