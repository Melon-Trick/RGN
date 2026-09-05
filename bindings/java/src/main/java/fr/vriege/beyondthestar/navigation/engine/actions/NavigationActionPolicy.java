package fr.vriege.beyondthestar.navigation.engine.actions;

import fr.vriege.beyondthestar.internal.NavigationDefaults;

/**
 * Native-owned execution limits, independent of the game's physical action implementation.
 * @param capacity positive number of simultaneous active executions for this registration
 * @param timeoutSeconds positive finite timeout measured in native update time, not wall time
 */
public record NavigationActionPolicy(long capacity, float timeoutSeconds) {
    /** Shared product default, customizable per registration. */
    public static final NavigationActionPolicy DEFAULT =
            new NavigationActionPolicy(1, NavigationDefaults.Runtime.Action.TIMEOUT_SECONDS);
    /** Rejects invalid capacities and timeouts before crossing the ABI. */
    public NavigationActionPolicy {
        if (capacity <= 0 || !Float.isFinite(timeoutSeconds) || timeoutSeconds <= 0) {
            throw new IllegalArgumentException("action capacity and timeout must be positive and finite");
        }
    }
}
