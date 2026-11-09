// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement.preparation;

/** Physical tolerances and maximum validation step; shared across domains and profiles. */
public record PreparationSettings(
    double positionError, double velocityError, double timeError, double maximumStep) {}
