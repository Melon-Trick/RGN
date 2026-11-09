// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import rgn.support.Revision;

/** Realized physical movement, independent of the planning domain. */
public record MovementPhase(
    State initial, State terminal, Revision model, double duration, double cost, Contact contact) {}
