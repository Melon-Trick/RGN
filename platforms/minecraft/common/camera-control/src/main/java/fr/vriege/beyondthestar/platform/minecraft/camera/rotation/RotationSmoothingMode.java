package fr.vriege.beyondthestar.platform.minecraft.camera.rotation;

/** Families of rotation followers supported by the camera controller. */
public enum RotationSmoothingMode {
    /** Immediately adopts the target angle. */
    SNAP,
    /** Advances at a fixed maximum angular speed. */
    CONSTANT_SPEED,
    /** Applies a frame-rate-independent exponential response. */
    EXPONENTIAL,
    /** Completes a target change over a fixed duration through an easing curve. */
    TIMED_EASING,
    /** Uses a second-order response with no overshoot at the critical damping ratio. */
    CRITICALLY_DAMPED,
    /** Uses a configurable physical spring which may deliberately overshoot. */
    DAMPED_SPRING,
    /** Bounds angular speed, acceleration and jerk for human-like tracking. */
    JERK_LIMITED
}
