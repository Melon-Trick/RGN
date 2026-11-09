// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement.preparation;

import java.util.List;
import rgn.geometry.Vec3;
import rgn.movement.CubicMovement;
import rgn.movement.SampledMovement;
import rgn.movement.State;
import rgn.support.Revision;

/**
 * An explicit sequence of host-described states, prepared with whole-body validation.
 * Lists are borrowed and stable through prepare; the native result owns its copies.
 */
public record MovementSequenceRequest(Revision world, Revision request, long body, Vec3 gravity,
    State start, State goal, List<CubicMovement> moves, List<SampledMovement> sampledMoves,
    List<Phase> phases, PreparationSettings settings, PreparationLimits limits) {
    public MovementSequenceRequest(Revision world, Revision request, long body, Vec3 gravity,
        State start, State goal, List<CubicMovement> moves, List<Phase> phases,
        PreparationSettings settings, PreparationLimits limits) {
        this(
            world, request, body, gravity, start, goal, moves, List.of(), phases, settings, limits);
    }

    /** Indices address moves first, then sampledMoves. Sampled durations count host ticks. */
    public record Phase(int moveIndex, State endpoint, double duration) {}
}
