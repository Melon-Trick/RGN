package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.navigation.query.PathResultStatus;

/** Metadata from one serialized native operation.
 * @param status operation result
 * @param generation captured topology generation
 * @param goal destination ID
 * @param nodeCount admitted nodes
 * @param portalCount admitted portals
 * @param expandedNodes expansions in the last call
 * @param reusedNodes finite values reused at refresh
 * @param queuedNodes remaining inconsistent nodes */
public record IncrementalInfo(
        PathResultStatus status,
        long generation,
        long goal,
        long nodeCount,
        long portalCount,
        long expandedNodes,
        long reusedNodes,
        long queuedNodes) {}
