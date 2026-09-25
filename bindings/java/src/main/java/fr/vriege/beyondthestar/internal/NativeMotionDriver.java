package fr.vriege.beyondthestar.internal;

import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.models.MotionControl;
import fr.vriege.beyondthestar.navigation.models.MotionDriverConfig;
import fr.vriege.beyondthestar.navigation.models.MotionDriverResult;
import fr.vriege.beyondthestar.navigation.models.MotionEnvironment;
import fr.vriege.beyondthestar.navigation.models.MotionState;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Shared driver marshalling. */
public final class NativeMotionDriver {
    private NativeMotionDriver() {}

    public static void writeSettings(MemorySegment settings, MotionDriverConfig config) {
        settings.set(JAVA_INT, 0, NativeAbi.MotionDriverSettings.SIZE);
        settings.set(JAVA_INT, 4, 1);
        settings.set(JAVA_FLOAT, NativeAbi.MotionDriverSettings.HORIZON, config.horizon());
        settings.set(JAVA_INT, NativeAbi.MotionDriverSettings.PREDICTION_STEPS, config.predictionSteps());
        settings.set(JAVA_INT, NativeAbi.MotionDriverSettings.SWEEPS, config.sweeps());
        settings.set(JAVA_DOUBLE, NativeAbi.MotionDriverSettings.ORIENTATION_WEIGHT, config.orientationWeight());
        settings.set(
                JAVA_DOUBLE, NativeAbi.MotionDriverSettings.ANGULAR_VELOCITY_WEIGHT, config.angularVelocityWeight());
    }

    public static MotionDriverResult drive(
            NativeFunctions functions,
            MemorySegment model,
            MotionState state,
            MotionControl previous,
            Vec3 desired,
            float dt,
            MotionEnvironment environment,
            MotionDriverConfig config) {
        try (var arena = Arena.ofConfined()) {
            var settings = NativeMemory.structure(arena, NativeAbi.MotionDriverSettings.SIZE);
            writeSettings(settings, config);
            var s = NativeMemory.structure(arena, NativeAbi.MotionState.SIZE);
            var c = NativeMemory.structure(arena, NativeAbi.MotionControl.SIZE);
            var e = NativeMemory.structure(arena, NativeAbi.MotionEnvironment.SIZE);
            var v = NativeMemory.structure(arena, 12);
            NativeMotionMemory.writeState(s, state);
            NativeMotionMemory.writeControl(c, previous);
            NativeMotionMemory.writeEnvironment(e, environment);
            NativeMemory.writeVec3(v, 0, desired);
            var output = NativeMemory.structure(arena, NativeAbi.MotionDriverResult.SIZE);
            output.set(JAVA_INT, 0, NativeAbi.MotionDriverResult.SIZE);
            output.set(JAVA_INT, 4, 1);
            functions.motionModelDrive(model, settings, e, s, c, v, dt, output);
            return new MotionDriverResult(
                    NativeMotionMemory.readStep(
                            output.asSlice(NativeAbi.MotionDriverResult.MOTION, NativeAbi.MotionStep.SIZE)),
                    NativeMotionMemory.readControl(
                            output.asSlice(NativeAbi.MotionDriverResult.CONTROL, NativeAbi.MotionControl.SIZE)),
                    output.get(JAVA_LONG, NativeAbi.MotionDriverResult.MODEL_STEPS));
        }
    }
}
