// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.ground;

import rgn.navigation.session.NavigationSession;
import rgn.support.Revision;

/** Ground opening data with the shared planning/execution session contract. */
public interface GroundSession extends NavigationSession {
    /** The static Ground search strategy field is superseded by the session strategy. */
    public record Input(GroundRequest ground, Revision source, Revision graph,
        long searchScratchBytes, long changedStates) {
        public Input {
            if (searchScratchBytes < 0 || changedStates < 0) {
                throw new IllegalArgumentException("Session limits must be nonnegative");
            }
        }
    }
}
