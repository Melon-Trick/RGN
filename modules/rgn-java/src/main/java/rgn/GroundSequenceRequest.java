// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.List;
import rgn.GroundRequest.Move;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;

/** An explicit sequence of host-described states, prepared with whole-body validation. */
public record GroundSequenceRequest(Revision world, Revision request, long body, Vec3 gravity,
                                    State start, State goal, List<Move> moves, List<Phase> phases,
                                    Settings settings, Limits limits) {
    /** Selects a movement by index, with a duration in the host's clock units. */
    public record Phase(int moveIndex, State endpoint, double duration) {}

    public record Settings(double positionError, double velocityError, double timeError, double maximumStep) {}

    public record Limits(long work, long inputBytes, long movementChoices, long sequencePhases,
                         long checkBytes, long sequenceScratchBytes, long sequenceBytes, long samplingBytes) {
        public Limits {
            if (work < 0 || inputBytes < 0 || movementChoices < 0 || sequencePhases < 0 || checkBytes < 0
                || sequenceScratchBytes < 0 || sequenceBytes < 0 || samplingBytes < 0) {
                throw new IllegalArgumentException("Limits must be nonnegative");
            }
        }
    }
}
