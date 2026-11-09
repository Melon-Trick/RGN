// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import rgn.navigation.NavigationPlan;
import rgn.support.Revision;

/** A revisable Ground–Volume session with source-qualified crossing IDs. */
public final class MixedSession extends NavigationSession {
    public record Crossing(long from, long target) {}

    public record Ports(Revision source, Crossing departure, Crossing arrival) {}

    private final Ports ports;

    MixedSession(NavigationPlan plan, Arena snapshot, long changedStates, Ports ports) {
        super(plan, snapshot, changedStates);
        this.ports = ports;
    }

    /** Both endpoints belong in the affected IDs when a crossing changes. */
    public Ports ports() {
        return ports;
    }
}
