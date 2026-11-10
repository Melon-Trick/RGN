// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import java.util.Objects;

/** Signed velocity constraints along the axis opposite gravity. */
public record GravityTransfer(Interval departureVelocity, Interval arrivalVelocity,
                              Interval initialChange, Interval terminalChange) {
    /** Inclusive interval. Infinite bounds express open-ended constraints. */
    public record Interval(double minimum, double maximum) {}

    public GravityTransfer {
        Objects.requireNonNull(departureVelocity);
        Objects.requireNonNull(arrivalVelocity);
        Objects.requireNonNull(initialChange);
        Objects.requireNonNull(terminalChange);
    }
}
