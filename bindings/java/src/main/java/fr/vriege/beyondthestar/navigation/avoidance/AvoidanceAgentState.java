package fr.vriege.beyondthestar.navigation.avoidance;

import fr.vriege.beyondthestar.geometry.Vec3;

/** Immutable observation copied from a native simulation.
 * @param position current position
 * @param velocity current selected velocity
 * @param preferredVelocity velocity requested before avoidance
 * @param stuckTime ContextSteering stalled time in seconds; zero for ORCA
 * @param recovering ContextSteering recovery state; false for ORCA
 */
public record AvoidanceAgentState(
        Vec3 position, Vec3 velocity, Vec3 preferredVelocity, float stuckTime, boolean recovering) {}
