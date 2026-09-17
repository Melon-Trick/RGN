package fr.vriege.beyondthestar.navigation.providers;

import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QueryServices;
import fr.vriege.beyondthestar.navigation.query.policy.TraversalPolicy;
import fr.vriege.beyondthestar.navigation.world.VolumeQueryView;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.function.BooleanSupplier;
import java.util.function.Consumer;
import java.util.function.Function;

/** Value policy with execution control scoped to the callback's thread and lifetime. */
public final class ProviderRequest implements AutoCloseable {
    private final PathQuery query;
    private final Optional<VolumeQueryView> volume;
    private final Optional<QueryServices> services;
    private final long attachedFeatures, budget, started = System.nanoTime();
    private final BooleanSupplier cancelled;
    private final Thread thread = Thread.currentThread();
    private boolean closed;
    private Consumer<NavigationPath> transfer;
    private ProviderResult transferred;
    private boolean transferFailed;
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
        this.query = Objects.requireNonNull(query)
                .withTraversal(new TraversalPolicy(
                        query.policy().traversal().fixedTraversalCost(), slopeWeight, actionWeight));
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
        return query.policy().traversal().slopeWeight();
    }
    /** Returns additional cost per explicit action.
     * @return additional cost per explicit action
     */
    public float actionWeight() {
        return query.policy().traversal().actionWeight();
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

    /** Installs the native complete-result writer before invoking host code.
     * @param writer scoped transfer operation
     * @hidden */
    public void attachResultWriter(Consumer<NavigationPath> writer) {
        requireActive();
        if (transfer != null) throw new IllegalStateException("result writer already attached");
        transfer = Objects.requireNonNull(writer);
    }

    /** Copies a complete native route into this query, retaining its immutable topology.
     * The source path may be closed immediately after this call. Return this exact result
     * from the callback; do not mix it with a point result. This preserves metadata, but
     * does not certify the path against a different world or agent configuration.
     * @param path existing native path from the same SDK
     * @param status success or partial, matching the source query outcome
     * @return callback result to return without modification */
    public ProviderResult complete(NavigationPath path, ProviderStatus status) {
        requireActive();
        try {
            if (status != ProviderStatus.SUCCESS && status != ProviderStatus.PARTIAL)
                throw new IllegalArgumentException("complete path requires success or partial status");
            if (transfer == null || transferred != null)
                throw new IllegalStateException("complete result writer unavailable or already used");
            transfer.accept(Objects.requireNonNull(path));
            transferred = new ProviderResult(status, List.of(), 0, 0, 0, 0);
            return transferred;
        } catch (RuntimeException failure) {
            transferFailed = true;
            throw failure;
        }
    }

    /** Checks whether the exact complete result was returned by the callback.
     * @param result callback result
     * @return whether the native writer already owns the route
     * @hidden */
    public boolean isCompleteResult(ProviderResult result) {
        requireActive();
        if (transferFailed || (transferred != null && transferred != result))
            throw new IllegalStateException("complete path mixed with another callback result");
        return transferred != null;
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
