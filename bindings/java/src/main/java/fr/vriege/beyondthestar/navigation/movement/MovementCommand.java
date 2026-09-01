package fr.vriege.beyondthestar.navigation.movement;

import fr.vriege.beyondthestar.geometry.Vec3;

/**
 * Kinematic command generated for one host-simulation update.
 *
 * <p>Fields are desired values, not proof the host actor can achieve them. A physics adapter should
 * clamp/translate them to forces, torques, motor targets or animation input and report the resulting
 * observed state on the next update.</p>
 *
 * @param desiredDirection normalized intended travel direction
 * @param desiredVelocity requested world-space velocity
 * @param desiredAcceleration requested world-space acceleration
 * @param desiredJerk requested change of acceleration per second
 * @param desiredForward requested facing direction
 * @param desiredUp requested local up direction
 * @param target current look-ahead/waypoint target
 * @param desiredSpeed scalar speed recommendation
 * @param remainingDistance estimated route distance remaining
 * @param pathPointIndex current discrete path-point index
 * @param reachedPathEnd whether the follower considers the route complete
 * @param valid whether the remaining command fields should be consumed
 */
public record MovementCommand(
        Vec3 desiredDirection,
        Vec3 desiredVelocity,
        Vec3 desiredAcceleration,
        Vec3 desiredJerk,
        Vec3 desiredForward,
        Vec3 desiredUp,
        Vec3 target,
        float desiredSpeed,
        float remainingDistance,
        long pathPointIndex,
        boolean reachedPathEnd,
        boolean valid) {}
