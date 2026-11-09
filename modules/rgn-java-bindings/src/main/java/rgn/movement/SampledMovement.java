// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import java.util.List;
import rgn.support.Revision;

/** Host-tick trace borrowed during prepare; the native plan owns its copy. */
public record SampledMovement(Revision model, State initial, List<SampledMovementStep> steps,
    Contact contact, double cost, int priority, long maximumBytes) {
    public SampledMovement {
        if (maximumBytes < 0) {
            throw new IllegalArgumentException("Trace limit must be nonnegative");
        }
    }
}
