// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.mission;

import java.util.Objects;
import java.util.Optional;

/** Typed operations on facts owned by one mission instance. */
public final class MissionFact {
    private MissionFact() {}

    public record Id(long value) {}

    public record Write(Id id, Optional<MissionValue> value) {
        public Write {
            Objects.requireNonNull(id);
            Objects.requireNonNull(value);
        }
        public static Write set(Id id, MissionValue value) {
            return new Write(id, Optional.of(value));
        }
        public static Write clear(Id id) {
            return new Write(id, Optional.empty());
        }
    }

    /** A ready reading with no value denotes a declared fact that is currently absent. */
    public record Reading(MissionStatus status, Optional<MissionValue> value) {}
}
