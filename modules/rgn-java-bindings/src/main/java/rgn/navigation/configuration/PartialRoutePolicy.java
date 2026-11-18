// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.configuration;

import java.util.Objects;
import java.util.Optional;
import rgn.movement.MovementModel;
import rgn.support.Revision;

/** Selects a host hold model. Build or resolve the profile while its handle is open. */
public record PartialRoutePolicy(Mode mode, Optional<MovementModel> hold, double holdDuration,
                                 double minimumProgress) {
    public enum Mode { DISABLED, DISCONNECTED, MISSING_DATA, EITHER }

    /** Copied configuration facts with the captured model's revision. */
    public record Selection(Mode mode, Optional<Revision> hold, double holdDuration,
                            double minimumProgress) {}

    public PartialRoutePolicy {
        Objects.requireNonNull(mode);
        Objects.requireNonNull(hold);
    }
    public static PartialRoutePolicy disabled() {
        return new PartialRoutePolicy(Mode.DISABLED, Optional.empty(), 0, 0);
    }
}
