package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.geometry.Vec3;

/** Coarse cost-to-go; not a collision or body certificate.
 * @param node region ID
 * @param next next region, zero at goal or when unreachable
 * @param cost cost-to-go; infinity when unreachable
 * @param direction toward the selected portal from this node's bounds center
 * @param reachable whether the goal is reachable
 * @param portalIndex captured graph portal index; -1 when absent
 * @param position world-space origin of the direction, not a body support certificate */
public record FlowEntry(
        long node, long next, double cost, Vec3 direction, boolean reachable, long portalIndex, Vec3 position) {
    /** Compatibility constructor for manually created entries without a known origin.
     * @param node region ID
     * @param next successor ID
     * @param cost cost-to-go
     * @param direction portal direction
     * @param reachable reachability flag
     * @param portalIndex captured portal index */
    public FlowEntry(long node, long next, double cost, Vec3 direction, boolean reachable, long portalIndex) {
        this(node, next, cost, direction, reachable, portalIndex, Vec3.ZERO);
    }
}
