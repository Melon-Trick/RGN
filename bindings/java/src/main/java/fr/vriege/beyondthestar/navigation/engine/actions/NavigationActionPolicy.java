package fr.vriege.beyondthestar.navigation.engine.actions;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;

/**
 * Native-owned execution limits, independent of the game's physical action implementation.
 * @param capacity positive number of simultaneous active executions for this registration
 * @param timeoutSeconds positive finite timeout measured in native update time, not wall time
 * @param requireLandingSupport require current physical support when the native engine consumes success
 */
public record NavigationActionPolicy(long capacity, float timeoutSeconds, boolean requireLandingSupport) {
    /** Creates a policy without a physical landing requirement.
     * @param capacity simultaneous execution capacity
     * @param timeoutSeconds native execution timeout
     */
    public NavigationActionPolicy(long capacity, float timeoutSeconds) {
        this(capacity, timeoutSeconds, false);
    }

    /** Configures physical landing admission independently of the action's navigation domain.
     * @param required whether unknown or unsupported contact must reject success
     * @return updated immutable policy
     */
    public NavigationActionPolicy withLandingSupport(boolean required) {
        return new NavigationActionPolicy(capacity, timeoutSeconds, required);
    }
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
