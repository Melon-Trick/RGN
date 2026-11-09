// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.session;

import java.lang.foreign.Arena;
import rgn.navigation.NavigationPlan;
import rgn.navigation.mixed.MixedSession;

/** A revisable Ground–Volume session with source-qualified crossing IDs. */
public final class NativeMixedSession extends NativeNavigationSession implements MixedSession {
    private final Ports ports;

    public NativeMixedSession(
        NavigationPlan plan, Arena snapshot, long changedStates, Ports ports) {
        super(plan, snapshot, changedStates);
        this.ports = ports;
    }

    /** Both endpoints belong in the affected IDs when a crossing changes. */
    public Ports ports() {
        return ports;
    }
}
