// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation;

import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.navigation.search.SearchSpace.Availability;

/** Closed native diagnostics shared by contexts/plans/sessions, not routing calculations. */
public final class NavigationValues {
    private NavigationValues() {}
    public enum Issue {
        NONE,
        INVALID_SETTINGS,
        INVALID_INPUT,
        SOURCE,
        STRATEGY,
        SEARCH,
        PATH,
        MOVEMENT,
        STALE,
        WORK_LIMIT,
        MEMORY_LIMIT,
        ALLOCATION_FAILURE,
        CALLBACK_FAILURE,
        UNSUPPORTED,
        NO_PATH
    }
    public enum Creation {
        READY,
        UNKNOWN_STRATEGY,
        INVALID_FACTORY,
        ALLOCATION_FAILURE,
        CALLBACK_FAILURE
    }
    public record Problem(Issue issue, Availability source, Creation strategy,
                          MovementStatus movement, MovementRefusal refusal) {}
}
