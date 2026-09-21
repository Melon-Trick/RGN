package fr.vriege.beyondthestar.navigation.providers;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.navigation.query.QueryCapabilities;
import fr.vriege.beyondthestar.navigation.query.QueryFeature;
import java.util.Objects;
import java.util.Set;
import java.util.function.LongSupplier;

/** Synchronous provider setup; the SDK creates and retains the result when the callback returns. */
public final class ProviderSetup {
    private Set<QueryFeature> services = Set.of();
    /** Declares attached services this implementation promises to honor.
     * @param value supported service features
     * @return this setup */
    public ProviderSetup services(Set<QueryFeature> value) {
        services = Set.copyOf(value);
        return this;
    }
    /** Returns supported attached services.
     * @return immutable declaration */
    public Set<QueryFeature> services() {
        return services;
    }

    private ProviderInspection inspection;
    private ProviderConstraint constraint;
    /** Sets optional inspection capture.
     * @param value callback, null disables it
     * @return this setup */
    public ProviderSetup inspection(ProviderInspection value) {
        inspection = value;
        return this;
    }
    /** Sets optional immutable collision capture.
     * @param value callback, null disables it
     * @return this setup */
    public ProviderSetup constraint(ProviderConstraint value) {
        constraint = value;
        return this;
    }
    /** Returns inspection callback.
     * @return optional callback */
    public ProviderInspection inspection() {
        return inspection;
    }
    /** Returns collision callback.
     * @return optional callback */
    public ProviderConstraint constraint() {
        return constraint;
    }

    private String name = "Host provider";
    private long domain;
    private Bounds3 bounds;
    private QueryCapabilities capabilities = new QueryCapabilities(Set.of(), Set.of(), Set.of(), Set.of(), Set.of());
    private LongSupplier revision = () -> 0;
    private ProviderStrategy strategy;
    /** Creates an unconfigured setup. */
    public ProviderSetup() {}
    /** Sets diagnostic name.
     * @param value diagnostic name
     * @return this setup
     */
    public ProviderSetup name(String value) {
        name = Objects.requireNonNull(value);
        return this;
    }
    /** Sets nonzero domain identity.
     * @param value nonzero domain identity
     * @return this setup
     */
    public ProviderSetup domain(long value) {
        domain = value;
        return this;
    }
    /** Sets authoritative query bounds.
     * @param value authoritative query bounds
     * @return this setup
     */
    public ProviderSetup bounds(Bounds3 value) {
        bounds = Objects.requireNonNull(value);
        return this;
    }
    /** Sets effective support declaration.
     * @param value effective support declaration
     * @return this setup
     */
    public ProviderSetup capabilities(QueryCapabilities value) {
        capabilities = Objects.requireNonNull(value);
        return this;
    }
    /** Sets thread-safe monotonically changing revision source.
     * @param value thread-safe monotonically changing revision source
     * @return this setup
     */
    public ProviderSetup revision(LongSupplier value) {
        revision = Objects.requireNonNull(value);
        return this;
    }
    /** Sets thread-safe implementation.
     * @param value thread-safe implementation
     * @return this setup
     */
    public ProviderSetup strategy(ProviderStrategy value) {
        strategy = Objects.requireNonNull(value);
        return this;
    }
    /** Returns diagnostic name.
     * @return diagnostic name
     */
    public String name() {
        return name;
    }
    /** Returns nonzero domain.
     * @return nonzero domain
     */
    public long domain() {
        return domain;
    }
    /** Returns query bounds.
     * @return query bounds
     */
    public Bounds3 bounds() {
        return Objects.requireNonNull(bounds, "bounds");
    }
    /** Returns support declaration.
     * @return support declaration
     */
    public QueryCapabilities capabilities() {
        return capabilities;
    }
    /** Returns revision callback.
     * @return revision callback
     */
    public LongSupplier revision() {
        return revision;
    }
    /** Returns query implementation.
     * @return query implementation
     */
    public ProviderStrategy strategy() {
        return Objects.requireNonNull(strategy, "strategy");
    }
}
