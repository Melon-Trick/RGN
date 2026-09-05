package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionPolicy;
import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionTarget;
import java.util.Objects;

/** Native-owned external action registration. Call from the Engine owner thread. */
public final class NavigationActionControls {
    private final NavigationEngine engine;

    NavigationActionControls(NavigationEngine engine) {
        this.engine = engine;
    }

    /**
     * Registers physical execution supplied by the host, without Java callbacks or timers.
     * Existing registrations are rejected. Agent capabilities must be granted separately.
     * @param target registry namespace
     * @param identity nonzero action, domain or transition identifier
     * @param policy native timeout and capacity
     */
    public void register(NavigationActionTarget target, long identity, NavigationActionPolicy policy) {
        engine.registerExternalAction(
                Objects.requireNonNull(target, "target"), identity, Objects.requireNonNull(policy, "policy"));
    }

    /**
     * Removes an inactive registration; active executions must first finish or be cancelled.
     * @param target registry namespace
     * @param identity registered identifier
     */
    public void unregister(NavigationActionTarget target, long identity) {
        engine.unregisterExternalAction(Objects.requireNonNull(target, "target"), identity);
    }
}
