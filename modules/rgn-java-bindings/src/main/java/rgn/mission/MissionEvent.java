// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.mission;

import java.util.Objects;

/** Input with an identity and a payload matching its declaration in the mission. */
public record MissionEvent(Id id, MissionValue value) {
    public record Id(long value) {}

    public MissionEvent {
        Objects.requireNonNull(id);
        Objects.requireNonNull(value);
    }
}
