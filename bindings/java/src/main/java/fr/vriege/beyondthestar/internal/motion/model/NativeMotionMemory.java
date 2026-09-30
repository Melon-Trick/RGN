package fr.vriege.beyondthestar.internal.motion.model;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.models.GroundVehicleMotionConfig;
import fr.vriege.beyondthestar.navigation.models.MotionControl;
import fr.vriege.beyondthestar.navigation.models.MotionEnvironment;
import fr.vriege.beyondthestar.navigation.models.MotionState;
import fr.vriege.beyondthestar.navigation.models.MotionStep;
import fr.vriege.beyondthestar.navigation.models.SixDofMotionConfig;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Shared marshalling for direct calls and host callbacks. */
public final class NativeMotionMemory {
    private NativeMotionMemory() {}

    private static void header(MemorySegment target, int size) {
        target.set(JAVA_INT, 0, size);
        target.set(JAVA_INT, 4, 1);
    }

    public static void writeState(MemorySegment target, MotionState value) {
        header(target, NativeAbi.MotionState.SIZE);
        NativeGeometry.writeTransform(
                target, NativeAbi.MotionState.TRANSFORM, value.position(), value.forward(), value.up());
        NativeGeometry.writeVec3(target, NativeAbi.MotionState.LINEAR_VELOCITY, value.linearVelocity());
        NativeGeometry.writeVec3(target, NativeAbi.MotionState.ANGULAR_VELOCITY, value.angularVelocity());
        target.set(JAVA_FLOAT, NativeAbi.MotionState.ENGINE_SPEED_RADIANS, value.engineSpeedRadians());
        target.set(JAVA_INT, NativeAbi.MotionState.GEAR, value.gear());
    }

    public static MotionState readState(MemorySegment source) {
        return new MotionState(
                NativeGeometry.readVec3(source, NativeAbi.MotionState.TRANSFORM),
                NativeGeometry.readVec3(source, NativeAbi.MotionState.TRANSFORM + 12),
                NativeGeometry.readVec3(source, NativeAbi.MotionState.TRANSFORM + 24),
                NativeGeometry.readVec3(source, NativeAbi.MotionState.LINEAR_VELOCITY),
                NativeGeometry.readVec3(source, NativeAbi.MotionState.ANGULAR_VELOCITY),
                source.get(JAVA_FLOAT, NativeAbi.MotionState.ENGINE_SPEED_RADIANS),
                source.get(JAVA_INT, NativeAbi.MotionState.GEAR));
    }

    public static void writeControl(MemorySegment target, MotionControl value) {
        header(target, NativeAbi.MotionControl.SIZE);
        target.set(JAVA_FLOAT, NativeAbi.MotionControl.THROTTLE, value.throttle());
        target.set(JAVA_FLOAT, NativeAbi.MotionControl.BRAKE, value.brake());
        target.set(JAVA_FLOAT, NativeAbi.MotionControl.STEERING, value.steering());
        target.set(JAVA_FLOAT, NativeAbi.MotionControl.PITCH, value.pitch());
        target.set(JAVA_FLOAT, NativeAbi.MotionControl.YAW, value.yaw());
        target.set(JAVA_FLOAT, NativeAbi.MotionControl.ROLL, value.roll());
        target.set(JAVA_FLOAT, NativeAbi.MotionControl.LIFT, value.lift());
    }

    public static MotionControl readControl(MemorySegment source) {
        return new MotionControl(
                source.get(JAVA_FLOAT, NativeAbi.MotionControl.THROTTLE),
                source.get(JAVA_FLOAT, NativeAbi.MotionControl.BRAKE),
                source.get(JAVA_FLOAT, NativeAbi.MotionControl.STEERING),
                source.get(JAVA_FLOAT, NativeAbi.MotionControl.PITCH),
                source.get(JAVA_FLOAT, NativeAbi.MotionControl.YAW),
                source.get(JAVA_FLOAT, NativeAbi.MotionControl.ROLL),
                source.get(JAVA_FLOAT, NativeAbi.MotionControl.LIFT));
    }

    public static void writeEnvironment(MemorySegment target, MotionEnvironment value) {
        header(target, NativeAbi.MotionEnvironment.SIZE);
        NativeGeometry.writeVec3(target, NativeAbi.MotionEnvironment.GRAVITY, value.gravity());
        NativeGeometry.writeVec3(target, NativeAbi.MotionEnvironment.SURFACE_NORMAL, value.surfaceNormal());
        target.set(JAVA_FLOAT, NativeAbi.MotionEnvironment.SURFACE_FRICTION, value.surfaceFriction());
        target.set(JAVA_FLOAT, NativeAbi.MotionEnvironment.FLUID_DENSITY, value.fluidDensity());
        target.set(JAVA_INT, NativeAbi.MotionEnvironment.GROUNDED, value.grounded() ? 1 : 0);
    }

    public static MotionEnvironment readEnvironment(MemorySegment source) {
        return new MotionEnvironment(
                NativeGeometry.readVec3(source, NativeAbi.MotionEnvironment.GRAVITY),
                NativeGeometry.readVec3(source, NativeAbi.MotionEnvironment.SURFACE_NORMAL),
                source.get(JAVA_FLOAT, NativeAbi.MotionEnvironment.SURFACE_FRICTION),
                source.get(JAVA_FLOAT, NativeAbi.MotionEnvironment.FLUID_DENSITY),
                source.get(JAVA_INT, NativeAbi.MotionEnvironment.GROUNDED) != 0);
    }

    public static void writeStep(MemorySegment target, MotionStep value) {
        header(target, NativeAbi.MotionStep.SIZE);
        writeState(target.asSlice(NativeAbi.MotionStep.STATE, NativeAbi.MotionState.SIZE), value.state());
        NativeGeometry.writeVec3(target, NativeAbi.MotionStep.LINEAR_ACCELERATION, value.linearAcceleration());
        NativeGeometry.writeVec3(target, NativeAbi.MotionStep.ANGULAR_ACCELERATION, value.angularAcceleration());
        target.set(JAVA_FLOAT, NativeAbi.MotionStep.TRACTION_USAGE, value.tractionUsage());
        target.set(JAVA_FLOAT, NativeAbi.MotionStep.ROLLOVER_RISK, value.rolloverRisk());
        target.set(JAVA_INT, NativeAbi.MotionStep.STALLED, value.stalled() ? 1 : 0);
    }

    public static MotionStep readStep(MemorySegment source) {
        return new MotionStep(
                readState(source.asSlice(NativeAbi.MotionStep.STATE, NativeAbi.MotionState.SIZE)),
                NativeGeometry.readVec3(source, NativeAbi.MotionStep.LINEAR_ACCELERATION),
                NativeGeometry.readVec3(source, NativeAbi.MotionStep.ANGULAR_ACCELERATION),
                source.get(JAVA_FLOAT, NativeAbi.MotionStep.TRACTION_USAGE),
                source.get(JAVA_FLOAT, NativeAbi.MotionStep.ROLLOVER_RISK),
                source.get(JAVA_INT, NativeAbi.MotionStep.STALLED) != 0);
    }

    public static void writeGroundVehicleMotion(MemorySegment target, GroundVehicleMotionConfig value, Arena arena) {
        header(target, NativeAbi.GroundVehicleMotionSettings.SIZE);
        target.set(JAVA_FLOAT, NativeAbi.GroundVehicleMotionSettings.MASS, value.mass());
        target.set(JAVA_FLOAT, NativeAbi.GroundVehicleMotionSettings.WHEEL_BASE, value.wheelBase());
        target.set(JAVA_FLOAT, NativeAbi.GroundVehicleMotionSettings.TRACK_WIDTH, value.trackWidth());
        target.set(JAVA_FLOAT, NativeAbi.GroundVehicleMotionSettings.CENTER_OF_MASS_HEIGHT, value.centerOfMassHeight());
        target.set(JAVA_FLOAT, NativeAbi.GroundVehicleMotionSettings.WHEEL_RADIUS, value.wheelRadius());
        target.set(JAVA_FLOAT, NativeAbi.GroundVehicleMotionSettings.MAXIMUM_ENGINE_FORCE, value.maximumEngineForce());
        target.set(JAVA_FLOAT, NativeAbi.GroundVehicleMotionSettings.MAXIMUM_BRAKE_FORCE, value.maximumBrakeForce());
        target.set(JAVA_FLOAT, NativeAbi.GroundVehicleMotionSettings.AERODYNAMIC_DRAG, value.aerodynamicDrag());
        target.set(JAVA_FLOAT, NativeAbi.GroundVehicleMotionSettings.ROLLING_RESISTANCE, value.rollingResistance());
        target.set(
                JAVA_FLOAT,
                NativeAbi.GroundVehicleMotionSettings.MAXIMUM_STEERING_RADIANS,
                value.maximumSteeringRadians());
        target.set(JAVA_FLOAT, NativeAbi.GroundVehicleMotionSettings.FINAL_DRIVE_RATIO, value.finalDriveRatio());
        target.set(JAVA_FLOAT, NativeAbi.GroundVehicleMotionSettings.IDLE_ENGINE_SPEED, value.idleEngineSpeed());
        target.set(JAVA_FLOAT, NativeAbi.GroundVehicleMotionSettings.REDLINE_ENGINE_SPEED, value.redlineEngineSpeed());
        var gears = arena.allocate(Math.max(1, value.gearRatios().size()) * 4L, 4);
        for (int i = 0; i < value.gearRatios().size(); i++)
            gears.set(JAVA_FLOAT, i * 4L, value.gearRatios().get(i));
        target.set(ADDRESS, NativeAbi.GroundVehicleMotionSettings.GEAR_RATIOS, gears);
        target.set(
                JAVA_LONG,
                NativeAbi.GroundVehicleMotionSettings.GEAR_COUNT,
                value.gearRatios().size());
    }

    public static void writeSixDofMotion(MemorySegment target, SixDofMotionConfig value) {
        header(target, NativeAbi.SixDofMotionSettings.SIZE);
        target.set(JAVA_FLOAT, NativeAbi.SixDofMotionSettings.MASS, value.mass());
        NativeGeometry.writeVec3(target, NativeAbi.SixDofMotionSettings.INERTIA, value.inertia());
        target.set(JAVA_FLOAT, NativeAbi.SixDofMotionSettings.MAXIMUM_THRUST, value.maximumThrust());
        target.set(JAVA_FLOAT, NativeAbi.SixDofMotionSettings.MAXIMUM_LIFT, value.maximumLift());
        target.set(JAVA_FLOAT, NativeAbi.SixDofMotionSettings.WING_AREA, value.wingArea());
        target.set(JAVA_FLOAT, NativeAbi.SixDofMotionSettings.LIFT_COEFFICIENT, value.liftCoefficient());
        target.set(JAVA_FLOAT, NativeAbi.SixDofMotionSettings.DRAG_COEFFICIENT, value.dragCoefficient());
        NativeGeometry.writeVec3(
                target, NativeAbi.SixDofMotionSettings.MAXIMUM_CONTROL_TORQUE, value.maximumControlTorque());
        target.set(JAVA_FLOAT, NativeAbi.SixDofMotionSettings.STALL_SPEED, value.stallSpeed());
        target.set(JAVA_FLOAT, NativeAbi.SixDofMotionSettings.GRAVITY_SCALE, value.gravityScale());
    }
}
