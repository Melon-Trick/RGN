// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;

/** Current native cubic interpreter parameters, not a named game action. */
public record
    MovementDescription(double maximumSpeed, double maximumAcceleration, double maximumRange,
                        double maximumDuration, double costPerSecond, double fixedCost,
                        int priority, MovementMetric metric, Contact contact,
                        EndpointSupport endpoints, OptionalDouble maximumControlAcceleration,
                        boolean poseFromWorld, Optional<GravityTransfer> transfer) {
    public MovementDescription {
        Objects.requireNonNull(metric);
        Objects.requireNonNull(contact);
        Objects.requireNonNull(endpoints);
        Objects.requireNonNull(maximumControlAcceleration);
        Objects.requireNonNull(transfer);
    }
}
