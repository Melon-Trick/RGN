package fr.vriege.rgn.internal.motion.execution;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.coordination.cbs.NativeCbsQuery;
import fr.vriege.rgn.internal.coordination.reservation.NativeReservation;
import fr.vriege.rgn.internal.coordination.reservation.NativeReservationRecovery;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.internal.geometry.NativeGeometry;
import fr.vriege.rgn.internal.motion.control.NativeControllerCodec;
import fr.vriege.rgn.internal.motion.model.NativeMotionDriver;
import fr.vriege.rgn.internal.motion.model.NativeMotionMemory;
import fr.vriege.rgn.internal.motion.schedule.NativeMotionSchedules;
import fr.vriege.rgn.internal.motion.schedule.NativeTimedPoints;
import fr.vriege.rgn.navigation.coordination.MotionScheduleConfig;
import fr.vriege.rgn.navigation.coordination.ReservationExecution;
import fr.vriege.rgn.navigation.coordination.ReservationRecovery;
import fr.vriege.rgn.navigation.coordination.ReservationRecoveryConfig;
import fr.vriege.rgn.navigation.coordination.Reservations;
import fr.vriege.rgn.navigation.models.DrivenConfig;
import fr.vriege.rgn.navigation.models.DrivenMovement;
import fr.vriege.rgn.navigation.models.DrivenReservationObservation;
import fr.vriege.rgn.navigation.models.DrivenSchedule;
import fr.vriege.rgn.navigation.models.DrivenState;
import fr.vriege.rgn.navigation.models.DrivenStatus;
import fr.vriege.rgn.navigation.models.DrivenStepReceipt;
import fr.vriege.rgn.navigation.models.DrivenStepResult;
import fr.vriege.rgn.navigation.models.ReservedDrivenMovement;
import fr.vriege.rgn.navigation.movement.MovementSupport;
import fr.vriege.rgn.navigation.query.PathResultStatus;
import fr.vriege.rgn.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.function.BiFunction;

/** Shared physical execution marshalling; no model or movement implementation in Java. */
public final class NativeDrivenMotion {
    private NativeDrivenMotion() {}

    static void writeState(MemorySegment out, DrivenState state) {
        NativeMotionMemory.writeStep(
                out.asSlice(NativeAbi.DrivenState.MOTION, NativeAbi.MotionStep.SIZE), state.motion());
        NativeMotionMemory.writeControl(
                out.asSlice(NativeAbi.DrivenState.CONTROL, NativeAbi.MotionControl.SIZE), state.control());
        NativeGeometry.writeVec3(out, NativeAbi.DrivenState.OBSERVED_ACCELERATION, state.observedAcceleration());
        out.set(JAVA_INT, NativeAbi.DrivenState.SUPPORT, state.support().nativeValue());
    }

    static DrivenState readState(MemorySegment in) {
        return new DrivenState(
                NativeMotionMemory.readStep(in.asSlice(NativeAbi.DrivenState.MOTION)),
                NativeMotionMemory.readControl(in.asSlice(NativeAbi.DrivenState.CONTROL)),
                NativeGeometry.readVec3(in, NativeAbi.DrivenState.OBSERVED_ACCELERATION),
                MovementSupport.values()[in.get(JAVA_INT, NativeAbi.DrivenState.SUPPORT)]);
    }

    public static MemorySegment input(
            Arena arena,
            NativeDrivenActions actions,
            MemorySegment controller,
            MemorySegment model,
            DrivenConfig config,
            DrivenState state) {
        var settings = NativeStructures.structure(arena, NativeAbi.DrivenSettings.SIZE);
        NativeMotionDriver.writeSettings(
                settings.asSlice(NativeAbi.DrivenSettings.DRIVER, NativeAbi.MotionDriverSettings.SIZE),
                config.driver());
        NativeMotionMemory.writeEnvironment(
                settings.asSlice(NativeAbi.DrivenSettings.ENVIRONMENT, NativeAbi.MotionEnvironment.SIZE),
                config.environment());
        settings.set(JAVA_INT, NativeAbi.DrivenSettings.PARKING_ENABLED, config.parkingEnabled() ? 1 : 0);
        settings.set(JAVA_FLOAT, NativeAbi.DrivenSettings.PARKING_SPEED, config.parkingSpeed());
        settings.set(JAVA_FLOAT, NativeAbi.DrivenSettings.PARKING_ANGULAR_SPEED, config.parkingAngularSpeed());
        actions.write(settings, config.actionPrediction());
        var observation = NativeStructures.structure(arena, NativeAbi.DrivenState.SIZE);
        writeState(observation, state);
        var result = NativeStructures.structure(arena, NativeAbi.DrivenInput.SIZE);
        result.set(ADDRESS, NativeAbi.DrivenInput.CONTROLLER, controller);
        result.set(ADDRESS, NativeAbi.DrivenInput.MODEL, model);
        result.set(ADDRESS, NativeAbi.DrivenInput.SETTINGS, settings);
        result.set(ADDRESS, NativeAbi.DrivenInput.OBSERVED, observation);
        return result;
    }

    public static DrivenMovement readMovement(MemorySegment value) {
        return new DrivenMovement(
                DrivenStatus.values()[value.get(JAVA_INT, NativeAbi.DrivenMovement.STATUS)],
                readState(value.asSlice(NativeAbi.DrivenMovement.NEXT)),
                NativeControllerCodec.readMovementCommand(value, NativeAbi.DrivenMovement.MOVEMENT),
                value.get(JAVA_LONG, NativeAbi.DrivenMovement.MODEL_STEPS));
    }

    public static DrivenMovement step(
            NativeFunctions functions,
            MemorySegment controller,
            MemorySegment model,
            DrivenConfig config,
            DrivenState state,
            float dt) {
        return executeStep(functions, controller, model, config, state, dt, false, (result, receipt) -> result);
    }

    public static DrivenStepResult<DrivenMovement> stepWithReceipt(
            NativeFunctions functions,
            MemorySegment controller,
            MemorySegment model,
            DrivenConfig config,
            DrivenState state,
            float dt) {
        return executeStep(functions, controller, model, config, state, dt, true, DrivenStepResult::new);
    }

    private static <T> T executeStep(
            NativeFunctions functions,
            MemorySegment controller,
            MemorySegment model,
            DrivenConfig config,
            DrivenState state,
            float dt,
            boolean includeReceipt,
            BiFunction<DrivenMovement, Optional<DrivenStepReceipt>, T> decode) {
        try (var actions = new NativeDrivenActions(functions);
                var arena = Arena.ofShared()) {
            var out = NativeStructures.structure(arena, NativeAbi.DrivenMovement.SIZE);
            var source = input(arena, actions, controller, model, config, state);
            var receipt = includeReceipt
                    ? NativeStructures.structure(arena, NativeAbi.DrivenStepReceipt.SIZE)
                    : MemorySegment.NULL;
            if (includeReceipt) functions.model().drivenStepWithReceipt(source, dt, out, receipt);
            else functions.model().drivenStep(source, dt, out);
            return decode.apply(
                    readMovement(out), includeReceipt ? NativeDrivenReceipt.read(receipt) : Optional.empty());
        }
    }

    public static DrivenSchedule schedule(
            NativeFunctions functions,
            MemorySegment controller,
            MemorySegment model,
            DrivenConfig config,
            DrivenState state,
            MotionScheduleConfig schedule) {
        try (var actions = new NativeDrivenActions(functions);
                var arena = Arena.ofShared()) {
            var settings = NativeStructures.structure(arena, NativeAbi.MotionScheduleSettings.SIZE);
            NativeMotionSchedules.writeSettings(settings, schedule);
            long capacity = Math.addExact(schedule.maximumSteps(), 2);
            var points = arena.allocate(Math.multiplyExact(capacity, NativeAbi.TimedPoint.SIZE), 8);
            var out = NativeStructures.structure(arena, NativeAbi.DrivenScheduleInfo.SIZE);
            functions
                    .model()
                    .drivenSchedule(
                            input(arena, actions, controller, model, config, state), settings, points, capacity, out);
            return readSchedule(out, points);
        }
    }

    public static DrivenSchedule readSchedule(MemorySegment out, MemorySegment points) {
        return new DrivenSchedule(
                PathResultStatus.values()[out.get(JAVA_INT, NativeAbi.DrivenScheduleInfo.PATH_STATUS)],
                NativeTimedPoints.read(points, out.get(JAVA_LONG, NativeAbi.DrivenScheduleInfo.POINT_COUNT)),
                readState(out.asSlice(NativeAbi.DrivenScheduleInfo.TERMINAL)),
                out.get(JAVA_LONG, NativeAbi.DrivenScheduleInfo.STEPS),
                out.get(JAVA_LONG, NativeAbi.DrivenScheduleInfo.MODEL_STEPS));
    }

    public static ReservedDrivenMovement reservedStep(
            NativeFunctions functions,
            MemorySegment controller,
            MemorySegment model,
            DrivenConfig config,
            DrivenState state,
            float dt,
            ReservationExecution binding,
            MemorySegment table) {
        return executeReservedStep(
                functions, controller, model, config, state, dt, binding, table, false, (result, receipt) -> result);
    }

    public static DrivenStepResult<ReservedDrivenMovement> reservedStepWithReceipt(
            NativeFunctions functions,
            MemorySegment controller,
            MemorySegment model,
            DrivenConfig config,
            DrivenState state,
            float dt,
            ReservationExecution binding,
            MemorySegment table) {
        return executeReservedStep(
                functions, controller, model, config, state, dt, binding, table, true, DrivenStepResult::new);
    }

    private static <T> T executeReservedStep(
            NativeFunctions functions,
            MemorySegment controller,
            MemorySegment model,
            DrivenConfig config,
            DrivenState state,
            float dt,
            ReservationExecution binding,
            MemorySegment table,
            boolean includeReceipt,
            BiFunction<ReservedDrivenMovement, Optional<DrivenStepReceipt>, T> decode) {
        try (var actions = new NativeDrivenActions(functions);
                var arena = Arena.ofShared()) {
            var sphere = arena.allocate(NativeAbi.DrivenReservationBody.SIZE, 8);
            NativeReservation.writeBody(sphere, binding);
            var out = NativeStructures.structure(arena, NativeAbi.ReservedDrivenMovement.SIZE);
            var source = input(arena, actions, controller, model, config, state);
            var receipt = includeReceipt
                    ? NativeStructures.structure(arena, NativeAbi.DrivenStepReceipt.SIZE)
                    : MemorySegment.NULL;
            if (includeReceipt)
                functions.model().drivenReservedStepWithReceipt(source, table, sphere, dt, out, receipt);
            else functions.model().drivenReservedStep(source, table, sphere, dt, out);
            var result = new ReservedDrivenMovement(
                    readMovement(out.asSlice(NativeAbi.ReservedDrivenMovement.DRIVEN)),
                    NativeReservation.readConflict(out.asSlice(NativeAbi.ReservedDrivenMovement.RESERVATION)),
                    out.get(JAVA_INT, NativeAbi.ReservedDrivenMovement.WAITING) != 0);
            return decode.apply(result, includeReceipt ? NativeDrivenReceipt.read(receipt) : Optional.empty());
        }
    }

    public static ReservationRecovery recover(
            NativeFunctions functions,
            Reservations owner,
            List<DrivenReservationObservation> input,
            ReservationRecoveryConfig config) {
        var observations = List.copyOf(input);
        if (observations.isEmpty() || observations.size() > config.maximumAgents())
            throw new IllegalArgumentException("invalid physical group size");
        var resources = new ArrayList<NativeResource>();
        resources.add(owner);
        for (var observation : observations) {
            if (observation.execution().table() != owner)
                throw new IllegalArgumentException("physical group uses another reservation table");
            if (observation.controller() != null) resources.add(observation.controller());
            resources.add(observation.model());
        }
        return NativeResource.borrowAll(functions, resources, handles -> {
            try (var actions = new NativeDrivenActions(functions);
                    var arena = Arena.ofShared()) {
                var agents = arena.allocate(
                        Math.multiplyExact((long) observations.size(), NativeAbi.DrivenReservationAgent.SIZE), 8);
                int index = 1;
                for (int i = 0; i < observations.size(); ++i) {
                    var entry = observations.get(i);
                    var controller = entry.controller() == null ? MemorySegment.NULL : handles.get(index++);
                    var model = handles.get(index++);
                    var agent = agents.asSlice(
                            (long) i * NativeAbi.DrivenReservationAgent.SIZE, NativeAbi.DrivenReservationAgent.SIZE);
                    agent.asSlice(NativeAbi.DrivenReservationAgent.INPUT, NativeAbi.DrivenInput.SIZE)
                            .copyFrom(input(arena, actions, controller, model, entry.config(), entry.observed()));
                    NativeReservation.writeBody(
                            agent.asSlice(NativeAbi.DrivenReservationAgent.BODY), entry.execution());
                }
                var buffers = NativeReservationRecovery.allocate(arena, observations.size(), config);
                return NativeCbsQuery.borrow(
                        functions,
                        config.cbsSettings(),
                        () -> {
                            functions
                                    .model()
                                    .drivenRecover(
                                            handles.getFirst(),
                                            agents,
                                            observations.size(),
                                            buffers.settings(),
                                            NativeReservationRecovery.descriptor(arena, buffers, observations.size()));
                            return NativeReservationRecovery.read(buffers, observations.size());
                        },
                        buffers.cbsSettings());
            }
        });
    }
}
