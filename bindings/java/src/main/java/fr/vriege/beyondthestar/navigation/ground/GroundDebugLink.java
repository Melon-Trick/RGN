package fr.vriege.beyondthestar.navigation.ground;

import fr.vriege.beyondthestar.geometry.Vec3;

/**
 * One Detour off-mesh traversal connection with its true takeoff and landing endpoints.
 *
 * @param start takeoff endpoint
 * @param end landing endpoint
 * @param radius endpoint acceptance radius
 * @param identifier stable unsigned link identifier
 * @param bidirectional whether traversal is accepted in both directions
 * @param corridor whether the final route corridor uses this connection
 */
public record GroundDebugLink(
        Vec3 start, Vec3 end, float radius, long identifier, boolean bidirectional, boolean corridor) {}
