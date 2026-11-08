// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.List;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Strategy;
import rgn.GroundRequest.Vec3;
import rgn.GroundSequenceRequest.SampledMove;
import rgn.GroundSequenceRequest.Settings;

/** Finite host graph. Inputs are stable during open and copied into the native plan. */
public record SampledSearchRequest(Revision world, Revision request, long body, Vec3 gravity,
                                   List<Node> nodes, int start, int goal, List<SampledMove> moves,
                                   Strategy strategy, Settings settings, Limits limits) {
    /** The ordered node and edge lists identify states and actions within this request. */
    public record Node(State state, List<Edge> edges) {}

    /** The sampled move must agree with the canonical states at both endpoints. */
    public record Edge(int target, int moveIndex) {}

    public record Limits(GroundSequenceRequest.Limits sequence, long sourceStates, long sourceBytes,
                         long searchStates, long queueEntries, long searchBytes, long pathBytes) {
        public Limits {
            if (sourceStates < 0 || sourceBytes < 0 || searchStates < 0 || queueEntries < 0
                || searchBytes < 0 || pathBytes < 0) {
                throw new IllegalArgumentException("Sampled search limits must be nonnegative");
            }
        }
    }
}
