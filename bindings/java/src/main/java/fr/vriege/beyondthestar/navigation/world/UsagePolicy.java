package fr.vriege.beyondthestar.navigation.world;

/** Application-defined usage bits; required must be allowed and cannot be blocked.
 * @param allowed permitted flags
 * @param required mandatory flags
 * @param blocked forbidden flags */
public record UsagePolicy(int allowed, int required, int blocked) {
    /** Validates the masks. */
    public UsagePolicy {
        if ((required & blocked) != 0 || (required & ~allowed) != 0)
            throw new IllegalArgumentException("conflicting usage masks");
    }
    /** Unrestricted usage.
     * @return policy */
    public static UsagePolicy defaults() {
        return new UsagePolicy(-1, 0, 0);
    }
    /** Replaces allowed flags.
     * @param value flags
     * @return policy */
    public UsagePolicy allowed(int value) {
        return new UsagePolicy(value, required, blocked);
    }
    /** Replaces required flags.
     * @param value flags
     * @return policy */
    public UsagePolicy required(int value) {
        return new UsagePolicy(allowed, value, blocked);
    }
    /** Replaces blocked flags.
     * @param value flags
     * @return policy */
    public UsagePolicy blocked(int value) {
        return new UsagePolicy(allowed, required, value);
    }
}
