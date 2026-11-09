// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import rgn.support.Revision;

/** Host-declared parameters of the current bounded cubic interpreter, not a host action. */
public record CubicMovement(Revision model, double speed, double acceleration, double range,
    double maximumDuration, double generationDistance, double duration, double costPerSecond,
    double fixedCost, int priority, MovementMetric metric, Contact contact,
    EndpointSupport endpoints) {}
