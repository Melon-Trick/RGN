package fr.vriege.beyondthestar.navigation.providers;

import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QueryServices;
import fr.vriege.beyondthestar.navigation.world.VolumeQueryView;
import java.util.Objects;
import java.util.Optional;
import java.util.function.BooleanSupplier;
import java.util.function.Function;

/** Value policy with execution control scoped to the callback's thread and lifetime. */
public final class ProviderRequest implements AutoCloseable {
    private final PathQuery query;
    private final Optional<VolumeQueryView> volume;
    private final Optional<QueryServices> services;
    private final float slopeWeight, actionWeight;
    private final long attachedFeatures, budget, started = System.nanoTime();
    private final BooleanSupplier cancelled;
    private final Thread thread = Thread.currentThread();
    private boolean closed;
    /** Infrastructure constructor.
     * @param query value policy
     * @param slopeWeight cost per vertical unit
     * @param actionWeight cost per action
     * @param attachedFeatures attached owner mask
     * @param budget remaining nanoseconds, negative for unlimited
     * @param cancelled native cooperative control
     * @hidden
     */
    public ProviderRequest(
            PathQuery query,
            float slopeWeight,
            float actionWeight,
            long attachedFeatures,
            long budget,
            BooleanSupplier cancelled) {
        this(query, slopeWeight, actionWeight, attachedFeatures, budget, cancelled, guard -> Optional.empty());
    }
    /** Creates a callback-scoped query with an optional volume adapter.
     * @param query value policy
     * @param slopeWeight vertical cost
     * @param actionWeight action cost
     * @param attachedFeatures owner mask
     * @param budget remaining time
     * @param cancelled cancellation probe
     * @param volumeFactory borrowed view factory
     * @hidden */
    public ProviderRequest(
            PathQuery query,
            float slopeWeight,
            float actionWeight,
            long attachedFeatures,
            long budget,
            BooleanSupplier cancelled,
            Function<Runnable, Optional<VolumeQueryView>> volumeFactory) {
        this(
                query,
                slopeWeight,
                actionWeight,
                attachedFeatures,
                budget,
                cancelled,
                volumeFactory,
                guard -> Optional.empty());
    }
    /** Creates scoped native views.
     * @param query value policy
     * @param slopeWeight vertical cost
     * @param actionWeight action cost
     * @param attachedFeatures owner mask
     * @param budget remaining time
     * @param cancelled cancellation probe
     * @param volumeFactory volume adapter
     * @param serviceFactory query service adapter
     * @hidden */
    public ProviderRequest(
            PathQuery query,
            float slopeWeight,
            float actionWeight,
            long attachedFeatures,
            long budget,
            BooleanSupplier cancelled,
            Function<Runnable, Optional<VolumeQueryView>> volumeFactory,
            Function<Runnable, Optional<QueryServices>> serviceFactory) {
        this.services = Objects.requireNonNull(serviceFactory.apply(this::requireActive));
        this.volume = Objects.requireNonNull(volumeFactory.apply(this::requireActive));
        this.query = Objects.requireNonNull(query);
        this.slopeWeight = slopeWeight;
        this.actionWeight = actionWeight;
        this.attachedFeatures = attachedFeatures;
        this.budget = budget;
        this.cancelled = Objects.requireNonNull(cancelled);
    }
    /** Returns complete owned value policy.
     * @return complete owned value policy
     */
    public PathQuery query() {
        return query;
    }
    /** Returns additional cost per vertical world unit.
     * @return additional cost per vertical world unit
     */
    public float slopeWeight() {
        return slopeWeight;
    }
    /** Returns additional cost per explicit action.
     * @return additional cost per explicit action
     */
    public float actionWeight() {
        return actionWeight;
    }
    /** Returns attached native owner identities; unsupported invocation is rejected by the host.
     * @return attached native owner identities; unsupported invocation is rejected by the host
     */
    public long attachedFeatures() {
        return attachedFeatures;
    }

    /** Returns the read-only volume for a planner callback; providers have no volume.
     * @return view usable only on this callback thread, before callback return */
    public Optional<VolumeQueryView> volume() {
        requireActive();
        return volume;
    }

    /** Returns borrowed attached-policy invocation services.
     * @return services, scoped to this callback */
    public Optional<QueryServices> services() {
        requireActive();
        return services;
    }

    private void requireActive() {
        if (closed || Thread.currentThread() != thread)
            throw new IllegalStateException("provider control is outside its callback");
    }
    /** Returns current cooperative cancellation state.
     * @return current cooperative cancellation state
     */
    public boolean cancelled() {
        requireActive();
        return cancelled.getAsBoolean();
    }
    /** Returns nanoseconds remaining, Long.MAX_VALUE for unlimited.
     * @return nanoseconds remaining, Long.MAX_VALUE for unlimited
     */
    public long remainingNanoseconds() {
        requireActive();
        return budget < 0 ? Long.MAX_VALUE : Math.max(0, budget - (System.nanoTime() - started));
    }
    /** Invalidates the borrowed execution control. */
    @Override
    public void close() {
        requireActive();
        closed = true;
    }
}
