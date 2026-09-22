package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.geometry.Vec3;

/** Coarse cost-to-go; not a collision or body certificate.
 * @param node region ID
 * @param next next region, zero at goal or when unreachable
 * @param cost cost-to-go; infinity when unreachable
 * @param direction toward the selected portal from this node's bounds center
 * @param reachable whether the goal is reachable
 * @param portalIndex captured graph portal index; -1 when absent */
public record FlowEntry(long node, long next, double cost, Vec3 direction, boolean reachable, long portalIndex) {}
