package fr.vriege.beyondthestar.navigation.world;

import java.util.Objects;

/** Fluent automatic transition policy; consumed by the owning configuration callback. */
public final class TransitionGenerationSetup {
    private TransitionGenerationConfig config = TransitionGenerationConfig.defaults();
    /** Starts from native defaults. */
    public TransitionGenerationSetup() {}
    /** Replaces the complete policy.
     * @param value configuration
     * @return this setup */
    public TransitionGenerationSetup config(TransitionGenerationConfig value) {
        config = Objects.requireNonNull(value);
        return this;
    }
    /** Copies the current policy.
     * @return immutable configuration */
    public TransitionGenerationConfig config() {
        return config;
    }
    /** Sets maximumGap.
     * @param value selected policy
     * @return this setup */
    public TransitionGenerationSetup maximumGap(float value) {
        return config(new TransitionGenerationConfig(
                value,
                config.endpointInset(),
                config.baseTraversalCost(),
                config.costPerUnit(),
                config.maximumProviderPairs(),
                config.maximumGeneratedTransitions(),
                config.action(),
                config.bidirectional(),
                config.validateEndpoints(),
                config.requireMatchingDomains()));
    }
    /** Sets endpointInset.
     * @param value selected policy
     * @return this setup */
    public TransitionGenerationSetup endpointInset(float value) {
        return config(new TransitionGenerationConfig(
                config.maximumGap(),
                value,
                config.baseTraversalCost(),
                config.costPerUnit(),
                config.maximumProviderPairs(),
                config.maximumGeneratedTransitions(),
                config.action(),
                config.bidirectional(),
                config.validateEndpoints(),
                config.requireMatchingDomains()));
    }
    /** Sets baseTraversalCost.
     * @param value selected policy
     * @return this setup */
    public TransitionGenerationSetup baseTraversalCost(float value) {
        return config(new TransitionGenerationConfig(
                config.maximumGap(),
                config.endpointInset(),
                value,
                config.costPerUnit(),
                config.maximumProviderPairs(),
                config.maximumGeneratedTransitions(),
                config.action(),
                config.bidirectional(),
                config.validateEndpoints(),
                config.requireMatchingDomains()));
    }
    /** Sets costPerUnit.
     * @param value selected policy
     * @return this setup */
    public TransitionGenerationSetup costPerUnit(float value) {
        return config(new TransitionGenerationConfig(
                config.maximumGap(),
                config.endpointInset(),
                config.baseTraversalCost(),
                value,
                config.maximumProviderPairs(),
                config.maximumGeneratedTransitions(),
                config.action(),
                config.bidirectional(),
                config.validateEndpoints(),
                config.requireMatchingDomains()));
    }
    /** Sets maximumProviderPairs.
     * @param value selected policy
     * @return this setup */
    public TransitionGenerationSetup maximumProviderPairs(long value) {
        return config(new TransitionGenerationConfig(
                config.maximumGap(),
                config.endpointInset(),
                config.baseTraversalCost(),
                config.costPerUnit(),
                value,
                config.maximumGeneratedTransitions(),
                config.action(),
                config.bidirectional(),
                config.validateEndpoints(),
                config.requireMatchingDomains()));
    }
    /** Sets maximumGeneratedTransitions.
     * @param value selected policy
     * @return this setup */
    public TransitionGenerationSetup maximumGeneratedTransitions(long value) {
        return config(new TransitionGenerationConfig(
                config.maximumGap(),
                config.endpointInset(),
                config.baseTraversalCost(),
                config.costPerUnit(),
                config.maximumProviderPairs(),
                value,
                config.action(),
                config.bidirectional(),
                config.validateEndpoints(),
                config.requireMatchingDomains()));
    }
    /** Sets action.
     * @param value selected policy
     * @return this setup */
    public TransitionGenerationSetup action(long value) {
        return config(new TransitionGenerationConfig(
                config.maximumGap(),
                config.endpointInset(),
                config.baseTraversalCost(),
                config.costPerUnit(),
                config.maximumProviderPairs(),
                config.maximumGeneratedTransitions(),
                value,
                config.bidirectional(),
                config.validateEndpoints(),
                config.requireMatchingDomains()));
    }
    /** Sets bidirectional.
     * @param value selected policy
     * @return this setup */
    public TransitionGenerationSetup bidirectional(boolean value) {
        return config(new TransitionGenerationConfig(
                config.maximumGap(),
                config.endpointInset(),
                config.baseTraversalCost(),
                config.costPerUnit(),
                config.maximumProviderPairs(),
                config.maximumGeneratedTransitions(),
                config.action(),
                value,
                config.validateEndpoints(),
                config.requireMatchingDomains()));
    }
    /** Sets validateEndpoints.
     * @param value selected policy
     * @return this setup */
    public TransitionGenerationSetup validateEndpoints(boolean value) {
        return config(new TransitionGenerationConfig(
                config.maximumGap(),
                config.endpointInset(),
                config.baseTraversalCost(),
                config.costPerUnit(),
                config.maximumProviderPairs(),
                config.maximumGeneratedTransitions(),
                config.action(),
                config.bidirectional(),
                value,
                config.requireMatchingDomains()));
    }
    /** Sets requireMatchingDomains.
     * @param value selected policy
     * @return this setup */
    public TransitionGenerationSetup requireMatchingDomains(boolean value) {
        return config(new TransitionGenerationConfig(
                config.maximumGap(),
                config.endpointInset(),
                config.baseTraversalCost(),
                config.costPerUnit(),
                config.maximumProviderPairs(),
                config.maximumGeneratedTransitions(),
                config.action(),
                config.bidirectional(),
                config.validateEndpoints(),
                value));
    }
}
