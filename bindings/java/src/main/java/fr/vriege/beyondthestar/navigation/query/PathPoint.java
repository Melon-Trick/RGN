package fr.vriege.beyondthestar.navigation.query;

import fr.vriege.beyondthestar.geometry.Vec3;

/**
 * One spatial sample returned by a native path query.
 *
 * @param position world-space point
 * @param direction recommended unit travel direction leaving the point
 * @param facingDirection recommended unit facing direction, which may differ from travel direction
 * @param clearance nearest-obstacle distance in world units at this sample
 * @param recommendedSpeed local speed recommendation produced by path/kinematic constraints
 */
public record PathPoint(Vec3 position, Vec3 direction, Vec3 facingDirection, float clearance, float recommendedSpeed) {}
