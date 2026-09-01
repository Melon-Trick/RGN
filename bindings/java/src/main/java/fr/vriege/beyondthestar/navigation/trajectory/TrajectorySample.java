package fr.vriege.beyondthestar.navigation.trajectory;

import fr.vriege.beyondthestar.geometry.Vec3;

/**
 * A distance-parametrized sample of a continuous trajectory.
 *
 * @param position world-space curve position
 * @param tangent local unit travel tangent
 * @param facing recommended unit facing direction
 * @param distance clamped/evaluated distance from trajectory start
 * @param normalizedDistance progress in the nominal range {@code [0, 1]}
 * @param curvature local curve curvature used for steering/speed policies
 * @param segment zero-based native curve-segment index
 */
public record TrajectorySample(
        Vec3 position,
        Vec3 tangent,
        Vec3 facing,
        float distance,
        float normalizedDistance,
        float curvature,
        long segment) {}
