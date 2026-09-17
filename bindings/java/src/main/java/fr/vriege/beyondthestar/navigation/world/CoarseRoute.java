package fr.vriege.beyondthestar.navigation.world;

import java.util.List;

/** Independent coarse routing result; requires provider-local fine pathfinding before execution.
 * @param nodes ordered node identities
 * @param portals directed crossings
 * @param estimatedCost coarse estimate
 * @param generation graph revision used for routing */
public record CoarseRoute(List<Long> nodes, List<TopologyPortal> portals, float estimatedCost, long generation) {
    /** Retains immutable sequences and checks their continuity. */
    public CoarseRoute {
        nodes = List.copyOf(nodes);
        portals = List.copyOf(portals);
        if (nodes.isEmpty()
                || portals.size() != nodes.size() - 1
                || !Float.isFinite(estimatedCost)
                || estimatedCost < 0) throw new IllegalArgumentException("invalid coarse route");
        for (int i = 0; i < portals.size(); i++)
            if (portals.get(i).from() != nodes.get(i) || portals.get(i).to() != nodes.get(i + 1))
                throw new IllegalArgumentException("discontinuous coarse route");
    }
}
