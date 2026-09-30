package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;

/** Automatic inter-provider topology policy. An action labels a link; execution is host-owned.
 * @param maximumGap native maximumGap policy
 * @param endpointInset native endpointInset policy
 * @param baseTraversalCost native baseTraversalCost policy
 * @param costPerUnit native costPerUnit policy
 * @param maximumProviderPairs native maximumProviderPairs policy
 * @param maximumGeneratedTransitions native maximumGeneratedTransitions policy
 * @param action native action policy
 * @param bidirectional native bidirectional policy
 * @param validateEndpoints native validateEndpoints policy
 * @param requireMatchingDomains native requireMatchingDomains policy
 */
public record TransitionGenerationConfig(
        float maximumGap,
        float endpointInset,
        float baseTraversalCost,
        float costPerUnit,
        long maximumProviderPairs,
        long maximumGeneratedTransitions,
        long action,
        boolean bidirectional,
        boolean validateEndpoints,
        boolean requireMatchingDomains) {
    /** Checks finite costs, geometry tolerances and positive work budgets. */
    public TransitionGenerationConfig {
        if (!Float.isFinite(maximumGap)
                || maximumGap < 0
                || !Float.isFinite(endpointInset)
                || endpointInset < 0
                || !Float.isFinite(baseTraversalCost)
                || baseTraversalCost < 0
                || !Float.isFinite(costPerUnit)
                || costPerUnit < 0
                || maximumProviderPairs <= 0
                || maximumGeneratedTransitions <= 0) throw new IllegalArgumentException("invalid transition policy");
    }
    /** Native default topology policy.
     * @return immutable configuration */
    public static TransitionGenerationConfig defaults() {
        return new TransitionGenerationConfig(
                NavigationDefaults.Runtime.Transition.MAXIMUM_GAP,
                NavigationDefaults.Runtime.Transition.ENDPOINT_INSET,
                0,
                NavigationDefaults.Runtime.Transition.COST_PER_UNIT,
                NavigationDefaults.Runtime.Transition.MAXIMUM_PROVIDER_PAIRS,
                NavigationDefaults.Runtime.Transition.MAXIMUM_GENERATED_TRANSITIONS,
                0,
                true,
                true,
                true);
    }
}
