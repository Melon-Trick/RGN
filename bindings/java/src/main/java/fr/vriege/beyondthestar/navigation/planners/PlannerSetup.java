package fr.vriege.beyondthestar.navigation.planners;

import fr.vriege.beyondthestar.navigation.providers.ProviderStrategy;
import fr.vriege.beyondthestar.navigation.query.QueryFeature;
import java.util.Objects;
import java.util.Set;

/** Configures a retained host search implementation using the shared path contract. */
public final class PlannerSetup {
    private Set<QueryFeature> services = Set.of();
    /** Declares attached services this implementation promises to honor.
     * @param value supported service features
     * @return this setup */
    public PlannerSetup services(Set<QueryFeature> value) {
        services = Set.copyOf(value);
        return this;
    }
    /** Returns supported attached services.
     * @return immutable declaration */
    public Set<QueryFeature> services() {
        return services;
    }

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
