// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.List;
import rgn.geometry.Vec3;
import rgn.movement.CubicMovement;
import rgn.movement.SampledMovement;
import rgn.movement.State;
import rgn.support.Revision;

/** An explicit sequence of host-described states, prepared with whole-body validation. */
public record GroundSequenceRequest(Revision world, Revision request, long body, Vec3 gravity,
    State start, State goal, List<CubicMovement> moves, List<SampledMovement> sampledMoves,
    List<Phase> phases, Settings settings, Limits limits) {
    public GroundSequenceRequest(Revision world, Revision request, long body, Vec3 gravity,
        State start, State goal, List<CubicMovement> moves, List<Phase> phases, Settings settings,
        Limits limits) {
        this(
            world, request, body, gravity, start, goal, moves, List.of(), phases, settings, limits);
    }

    /** Indices address moves first, then sampledMoves. Sampled durations count host ticks. */
    public record Phase(int moveIndex, State endpoint, double duration) {}

    public record
        Settings(double positionError, double velocityError, double timeError, double maximumStep) {
    }

    public record Limits(long work, long inputBytes, long movementChoices, long sequencePhases,
        long checkBytes, long sequenceScratchBytes, long sequenceBytes, long samplingBytes) {
        public Limits {
            if (work < 0 || inputBytes < 0 || movementChoices < 0 || sequencePhases < 0
                || checkBytes < 0 || sequenceScratchBytes < 0 || sequenceBytes < 0
                || samplingBytes < 0) {
                throw new IllegalArgumentException("Limits must be nonnegative");
            }
        }
    }
}
