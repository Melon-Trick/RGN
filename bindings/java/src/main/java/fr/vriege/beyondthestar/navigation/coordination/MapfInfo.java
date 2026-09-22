package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.navigation.query.PathResultStatus;

/** Native CBS diagnostics. noPath applies to the configured finite horizon.
 *
 * @param status native status
 * @param generation captured graph generation
 *
 * @param highLevelNodes generated constraint-tree nodes
 * @param expandedStates total single-agent expansions
 *
 * @param conflicts resolved conflict witnesses
 * @param routeCount published routes
 * @param sumArrivalSeconds sum of final arrival times */
public record MapfInfo(
        PathResultStatus status,
        long generation,
        long highLevelNodes,
        long expandedStates,
        long conflicts,
        long routeCount,
        double sumArrivalSeconds) {}
