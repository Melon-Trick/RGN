// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.search;

import java.util.List;
import rgn.geometry.Vec3;
import rgn.movement.SampledMovement;
import rgn.movement.State;
import rgn.movement.preparation.PreparationLimits;
import rgn.movement.preparation.PreparationSettings;
import rgn.support.Revision;

/** Finite host graph. Inputs are stable during open and copied into the native plan. */
public record SampledSearchRequest(Revision world, Revision request, long body, Vec3 gravity,
    List<Node> nodes, int start, int goal, List<SampledMovement> moves, SearchStrategy strategy,
    PreparationSettings settings, Limits limits) {
    /** The ordered node and edge lists identify states and actions within this request. */
    public record Node(State state, List<Edge> edges) {}

    /** The sampled move must agree with the canonical states at both endpoints. */
    public record Edge(int target, int moveIndex) {}

    public record Limits(PreparationLimits sequence, long sourceStates, long sourceBytes,
        long searchStates, long queueEntries, long searchBytes, long pathBytes) {
        public Limits {
            if (sourceStates < 0 || sourceBytes < 0 || searchStates < 0 || queueEntries < 0
                || searchBytes < 0 || pathBytes < 0) {
                throw new IllegalArgumentException("Sampled search limits must be nonnegative");
            }
        }
    }
}
