package fr.vriege.beyondthestar.navigation.providers;

/** Thread-safe host implementation of one provider's path query. */
@FunctionalInterface
public interface ProviderStrategy {
    /** Calculates a route; never retains the borrowed control beyond this call.
     * @param request complete value policy and scoped execution control
     * @return owned result
     */
    ProviderResult findPath(ProviderRequest request);
}
