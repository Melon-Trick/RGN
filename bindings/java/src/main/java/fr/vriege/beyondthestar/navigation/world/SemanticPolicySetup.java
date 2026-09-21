package fr.vriege.beyondthestar.navigation.world;
/** Mutable semantic admission setup. */
public final class SemanticPolicySetup {
    private int allowedSemanticsMask = SemanticPolicyConfig.defaults().allowedSemanticsMask();
    private boolean allowBlockedAreas;

    SemanticPolicySetup() {}
    /** Sets raw mask.
     * @param value raw mask
     * @return this setup */
    public SemanticPolicySetup allowedSemanticsMask(int value) {
        allowedSemanticsMask = value;
        return this;
    }
    /** Sets permitted descriptions; empty denies described areas.
     * @param values permitted descriptions; empty denies described areas
     * @return this setup */
    public SemanticPolicySetup allowedSemantics(SemanticKind... values) {
        allowedSemanticsMask = 0;
        for (var value : values) allowedSemanticsMask |= value.mask();
        return this;
    }
    /** Sets blocked override.
     * @param value blocked override
     * @return this setup */
    public SemanticPolicySetup allowBlockedAreas(boolean value) {
        allowBlockedAreas = value;
        return this;
    }

    SemanticPolicyConfig value() {
        return new SemanticPolicyConfig(allowedSemanticsMask, allowBlockedAreas);
    }
}
