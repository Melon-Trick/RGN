package fr.vriege.beyondthestar.internal.calls.engine.coordination;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.runtime.NativeCallContext;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandle;

/** Typed engineCoordination ABI adapter; execution remains native. */
public final class NativeEngineCoordinationCalls {
    private final NativeCallContext context;
    private final MethodHandle enginePrepareMovingFormation;
    private final MethodHandle engineUpdateMovingFormation;
    private final MethodHandle engineSetCongestion;
    private final MethodHandle engineCollectCongestion;
    private final MethodHandle engineSetReservationExecution;
    private final MethodHandle engineReservationExecutionStatus;
    private final MethodHandle engineRecoverReservations;
    private final MethodHandle engineReplanReservations;
    private final MethodHandle engineNavigateReservations;
    private final MethodHandle engineNavigateFormation;
    private final MethodHandle engineReconsiderReservations;
    private final MethodHandle engineSetTraffic;
    private final MethodHandle engineGetTraffic;
    private final MethodHandle engineReservationTrajectory;
    private final MethodHandle engineModelRecoverReservations;
    private final MethodHandle engineModelReplanReservations;
    private final MethodHandle engineModelNavigateReservations;
    private final MethodHandle engineModelNavigateFormation;
    private final MethodHandle engineModelReconsiderReservations;
    private final MethodHandle engineReplanCatalog;
    private final MethodHandle engineNavigateCatalog;

    public NativeEngineCoordinationCalls(NativeCallContext context) {
        this.context = context;
        Linker linker = this.context.linker();
        MemorySegment dispatch = this.context.dispatch();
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
        engineSetCongestion = bind(linker, dispatch, NativeAbi.Api.ENGINE_SET_CONGESTION, ofInt(ADDRESS, ADDRESS));
        engineCollectCongestion = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_COLLECT_CONGESTION,
                ofInt(ADDRESS, ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_LONG, JAVA_DOUBLE, JAVA_FLOAT, JAVA_FLOAT));
        engineSetReservationExecution = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_SET_RESERVATION_EXECUTION,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, JAVA_LONG, JAVA_FLOAT, ADDRESS));
        engineReservationExecutionStatus = bind(
                linker, dispatch, NativeAbi.Api.ENGINE_RESERVATION_EXECUTION_STATUS, ofInt(ADDRESS, ADDRESS, ADDRESS));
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
        engineNavigateFormation = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_NAVIGATE_FORMATION,
                ofInt(
                        ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS,
                        ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS, JAVA_LONG, ADDRESS));
        engineReconsiderReservations = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_RECONSIDER_RESERVATIONS,
                ofInt(ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
        engineSetTraffic = bind(linker, dispatch, NativeAbi.Api.ENGINE_SET_TRAFFIC, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineGetTraffic = bind(linker, dispatch, NativeAbi.Api.ENGINE_GET_TRAFFIC, ofInt(ADDRESS, ADDRESS, ADDRESS));
        engineReservationTrajectory = bind(
                linker,
                dispatch,
                NativeAbi.Api.ENGINE_RESERVATION_TRAJECTORY,
                ofInt(ADDRESS, ADDRESS, ADDRESS, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS, ADDRESS, ADDRESS, ADDRESS));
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
    }

    public void enginePrepareMovingFormation(
            MemorySegment engine,
            MemorySegment table,
            MemorySegment observations,
            long count,
            MemorySegment frames,
            long frameCount,
            MemorySegment settings,
            MemorySegment output) {
        this.context.check(intCall(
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

    public void engineUpdateMovingFormation(
            MemorySegment engine,
            MemorySegment program,
            MemorySegment observations,
            long count,
            MemorySegment execution,
            MemorySegment info,
            MemorySegment next_states,
            MemorySegment next_commands) {
        this.context.check(intCall(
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
            this.context.check(intCall(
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

    public void engineSetTraffic(MemorySegment engine, MemorySegment agent, MemorySegment config) {
        this.context.check(intCall(engineSetTraffic, engine, agent, config));
    }

    public void engineGetTraffic(MemorySegment engine, MemorySegment agent, MemorySegment output) {
        this.context.check(intCall(engineGetTraffic, engine, agent, output));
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
            this.context.check(intCall(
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
            this.context.check(intCall(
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
            this.context.check(intCall(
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
            this.context.check(intCall(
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
        this.context.check(intCall(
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
        this.context.check(
                intCall(engineSetReservationExecution, engine, agent, table, revision, identity, radius, offset));
    }

    public void engineReservationExecutionStatus(MemorySegment engine, MemorySegment agent, MemorySegment output) {
        this.context.check(intCall(engineReservationExecutionStatus, engine, agent, output));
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
        this.context.check(intCall(
                engineCollectCongestion, engine, source, domain, identity, revision, seconds, padding, pressure));
    }

    public void engineSetCongestion(MemorySegment engine, MemorySegment congestion) {
        this.context.check(intCall(engineSetCongestion, engine, congestion));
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
            this.context.check(intCall(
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
            this.context.check(intCall(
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
}
