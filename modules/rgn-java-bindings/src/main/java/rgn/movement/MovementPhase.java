// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import rgn.geometry.Vec3;
import rgn.support.Revision;

/** Realized physical movement, independent of the planning domain. */
public record MovementPhase(
    State initial, State terminal, Revision model, double duration, double cost, Contact contact,
    Vec3 initialVelocityChange, Vec3 terminalVelocityChange, long extension) {
    private static final Vec3 ZERO = new Vec3(0, 0, 0);

    public MovementPhase(State initial, State terminal, Revision model, double duration,
                         double cost, Contact contact, Vec3 initialVelocityChange,
                         Vec3 terminalVelocityChange) {
        this(initial, terminal, model, duration, cost, contact, initialVelocityChange,
             terminalVelocityChange, 0);
    }

    public MovementPhase(State initial, State terminal, Revision model, double duration,
                         double cost, Contact contact) {
        this(initial, terminal, model, duration, cost, contact, ZERO, ZERO);
    }
}
