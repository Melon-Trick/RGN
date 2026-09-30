package fr.vriege.beyondthestar.internal.motion.execution;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.coordination.reservation.NativeReservation;
import fr.vriege.beyondthestar.internal.coordination.reservation.NativeReservationCbs;
import fr.vriege.beyondthestar.internal.coordination.reservation.NativeReservationRecovery;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.motion.control.NativeControllerCodec;
import fr.vriege.beyondthestar.internal.motion.model.NativeMotionDriver;
import fr.vriege.beyondthestar.internal.motion.model.NativeMotionMemory;
import fr.vriege.beyondthestar.internal.motion.schedule.NativeMotionSchedules;
import fr.vriege.beyondthestar.internal.motion.schedule.NativeTimedPoints;
import fr.vriege.beyondthestar.navigation.coordination.MotionScheduleConfig;
import fr.vriege.beyondthestar.navigation.coordination.ReservationExecution;
import fr.vriege.beyondthestar.navigation.coordination.ReservationRecovery;
import fr.vriege.beyondthestar.navigation.coordination.ReservationRecoveryConfig;
import fr.vriege.beyondthestar.navigation.coordination.Reservations;
import fr.vriege.beyondthestar.navigation.models.DrivenConfig;
import fr.vriege.beyondthestar.navigation.models.DrivenMovement;
import fr.vriege.beyondthestar.navigation.models.DrivenReservationObservation;
import fr.vriege.beyondthestar.navigation.models.DrivenSchedule;
import fr.vriege.beyondthestar.navigation.models.DrivenState;
import fr.vriege.beyondthestar.navigation.models.DrivenStatus;
import fr.vriege.beyondthestar.navigation.models.ReservedDrivenMovement;
import fr.vriege.beyondthestar.navigation.movement.MovementSupport;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;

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
        try (var actions = new NativeDrivenActions(functions);
                var arena = Arena.ofShared()) {
            var out = NativeStructures.structure(arena, NativeAbi.DrivenMovement.SIZE);
            functions.model().drivenStep(input(arena, actions, controller, model, config, state), dt, out);
            return readMovement(out);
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
        try (var actions = new NativeDrivenActions(functions);
                var arena = Arena.ofShared()) {
            var sphere = arena.allocate(NativeAbi.DrivenReservationBody.SIZE, 8);
            NativeReservation.writeBody(sphere, binding);
            var out = NativeStructures.structure(arena, NativeAbi.ReservedDrivenMovement.SIZE);
            functions
                    .model()
                    .drivenReservedStep(
                            input(arena, actions, controller, model, config, state), table, sphere, dt, out);
            return new ReservedDrivenMovement(
                    readMovement(out.asSlice(NativeAbi.ReservedDrivenMovement.DRIVEN)),
                    NativeReservation.readConflict(out.asSlice(NativeAbi.ReservedDrivenMovement.RESERVATION)),
                    out.get(JAVA_INT, NativeAbi.ReservedDrivenMovement.WAITING) != 0);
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
                return NativeReservationCbs.borrow(
                        functions,
                        config,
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
                        buffers);
            }
        });
    }
}
