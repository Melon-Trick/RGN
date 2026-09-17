package fr.vriege.beyondthestar.navigation.world;

/** Counts captured from one native generation.
 * @param nodeCount registered nodes
 * @param portalCount directed portals
 * @param generation publication identity */
public record TopologyInfo(long nodeCount, long portalCount, long generation) {}
