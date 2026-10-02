package fr.vriege.rgn.navigation.coordination;

import fr.vriege.rgn.geometry.Vec3;

/**
 * Target assignment; use native routing and reservations before moving the body.
 * @param agent owner
 * @param slot target identity
 * @param position world target
 * @param cost weighted assignment cost
 */
public record FormationAssignment(long agent, long slot, Vec3 position, double cost) {}
