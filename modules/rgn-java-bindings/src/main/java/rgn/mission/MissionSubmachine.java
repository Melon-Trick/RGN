// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.mission;

import java.util.Objects;
import rgn.mission.StateMachine.StateId;

/** A state owns a child definition with typed event and fact ports. */
public record MissionSubmachine(StateId owner, StateMachine definition, MissionEvent.Id completed,
                                Limits limits) {
    public MissionSubmachine {
        Objects.requireNonNull(owner);
        Objects.requireNonNull(definition);
        Objects.requireNonNull(completed);
        Objects.requireNonNull(limits);
    }

    public record Limits(long maximumBytes, long maximumScratchBytes, long maximumActiveTimers) {
        public Limits {
            if (maximumBytes < 0 || maximumScratchBytes < 0 || maximumActiveTimers < 0)
                throw new IllegalArgumentException("Negative submachine limit");
        }
    }

    public record EventPort(MissionEvent.Id parent, MissionEvent.Id child) {
        public EventPort {
            Objects.requireNonNull(parent);
            Objects.requireNonNull(child);
        }
    }

    public record OutputPort(MissionFact.Id child, MissionFact.Id parent) {
        public OutputPort {
            Objects.requireNonNull(child);
            Objects.requireNonNull(parent);
        }
    }
}
