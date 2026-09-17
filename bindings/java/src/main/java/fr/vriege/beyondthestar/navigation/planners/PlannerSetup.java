package fr.vriege.beyondthestar.navigation.planners;

import fr.vriege.beyondthestar.navigation.providers.ProviderStrategy;
import java.util.Objects;

/** Configures a retained host search implementation using the shared path contract. */
public final class PlannerSetup {
    private String name = "Host planner";
    private ProviderStrategy strategy;
    /** Creates an unconfigured planner. */
    public PlannerSetup() {}
    /** Sets diagnostic name.
     * @param value name
     * @return this setup */
    public PlannerSetup name(String value) {
        name = Objects.requireNonNull(value);
        return this;
    }
    /** Sets thread-safe search implementation.
     * @param value implementation
     * @return this setup */
    public PlannerSetup strategy(ProviderStrategy value) {
        strategy = Objects.requireNonNull(value);
        return this;
    }
    /** Returns diagnostic name.
     * @return name */
    public String name() {
        return name;
    }
    /** Returns configured implementation.
     * @return implementation */
    public ProviderStrategy strategy() {
        return Objects.requireNonNull(strategy, "strategy");
    }
}
