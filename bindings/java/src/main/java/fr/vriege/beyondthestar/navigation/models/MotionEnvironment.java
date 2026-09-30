package fr.vriege.beyondthestar.navigation.models;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults.Motion.Environment;

/** Immutable motion values in world distance units, seconds and radians.
 *
 * @param gravity gravity value
 *
 * @param surfaceNormal surfaceNormal value
 *
 * @param surfaceFriction surfaceFriction value
 *
 * @param fluidDensity fluidDensity value
 *
 * @param grounded grounded value
 */
public record MotionEnvironment(
        Vec3 gravity, Vec3 surfaceNormal, float surfaceFriction, float fluidDensity, boolean grounded) {
    /** Native default values.
     * @return default configuration */
    public static MotionEnvironment defaults() {
        return new MotionEnvironment(
                new Vec3(Environment.GRAVITY_X, Environment.GRAVITY_Y, Environment.GRAVITY_Z),
                new Vec3(0, 0, 1),
                Environment.SURFACE_FRICTION,
                Environment.FLUID_DENSITY,
                true);
    }
}
