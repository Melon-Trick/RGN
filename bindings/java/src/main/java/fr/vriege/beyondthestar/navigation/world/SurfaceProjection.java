package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.geometry.Vec3;

/** Closest Surface point. Patch identity belongs to its tile generation.
 * @param patch local patch identity
 * @param position projected position
 * @param normal surface normal
 * @param distance projection distance */
public record SurfaceProjection(long patch, Vec3 position, Vec3 normal, float distance) {}
