package fr.vriege.beyondthestar.navigation.world;

import java.util.function.Consumer;

/** Shared semantic admission policy.
 * @param allowedSemanticsMask permitted categories, all bits allowed by default
 * @param allowBlockedAreas permits metadata marked blocked when its category is allowed */
public record SemanticPolicyConfig(int allowedSemanticsMask, boolean allowBlockedAreas) {
    /** Creates the default native admission policy.
     * @return native defaults */
    public static SemanticPolicyConfig defaults() {
        return new SemanticPolicyConfig(-1, false);
    }
    /** Configures admission without a terminal builder call.
     * @param configure synchronous setup
     * @return immutable policy */
    public static SemanticPolicyConfig configure(Consumer<SemanticPolicySetup> configure) {
        var setup = new SemanticPolicySetup();
        configure.accept(setup);
        return setup.value();
    }
}
