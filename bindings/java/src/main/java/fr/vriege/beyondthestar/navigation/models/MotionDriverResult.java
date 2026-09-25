package fr.vriege.beyondthestar.navigation.models;

/** Native actuator search output. The host validates contacts before applying motion.
 * @param motion integrated physical state
 * @param control selected actuators
 * @param modelSteps number of physical model calls, including probes
 */
public record MotionDriverResult(MotionStep motion, MotionControl control, long modelSteps) {}
