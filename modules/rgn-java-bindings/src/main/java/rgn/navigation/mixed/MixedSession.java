// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.mixed;

import rgn.navigation.session.NavigationSession;
import rgn.support.Revision;

/** A revisable Ground/Volume session with source-qualified crossing IDs. */
public interface MixedSession extends NavigationSession {
    public record Crossing(long from, long target) {}

    public record Ports(Revision source, Crossing departure, Crossing arrival) {}

    /** Both endpoints belong in the affected IDs when a crossing changes. */
    Ports ports();
}
