// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.List;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Contact;
import rgn.GroundRequest.Move;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;

/** An explicit sequence of host-described states, prepared with whole-body validation. */
public record GroundSequenceRequest(Revision world, Revision request, long body, Vec3 gravity,
                                    State start, State goal, List<Move> moves, List<SampledMove> sampledMoves,
                                    List<Phase> phases, Settings settings, Limits limits) {
    public GroundSequenceRequest(Revision world, Revision request, long body, Vec3 gravity,
                                 State start, State goal, List<Move> moves, List<Phase> phases,
                                 Settings settings, Limits limits) {
        this(world, request, body, gravity, start, goal, moves, List.of(), phases, settings, limits);
    }

    /** Indices address moves first, then sampledMoves. Sampled durations count host ticks. */
    public record Phase(int moveIndex, State endpoint, double duration) {}

    /** Immutable for the duration of prepare. The native plan owns its copy of the trace. */
    public record SampledMove(Revision model, State initial, List<SampledStep> steps, Contact contact,
                              double cost, int priority, long maximumBytes) {
        public SampledMove {
            if (maximumBytes < 0) {
                throw new IllegalArgumentException("Trace limit must be nonnegative");
            }
        }
    }

    /** End-of-tick state and the enclosure of the entire reference sweep in that tick. */
    public record SampledStep(State terminal, Bounds sweep) {}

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
