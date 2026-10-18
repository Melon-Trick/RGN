package fr.vriege.rgn.navigation.coordination.guidance;

/** Cumulative native proposal work, including work consumed before refusal.
 * Counters retain all unsigned 64-bit patterns in Java longs. Use Long.compareUnsigned
 * for ordering and Long.toUnsignedString for display; native overflow is still refused.
 * @param broadVisits sphere bounds inspected
 * @param pairChecks exact sphere separation queries
 * @param terrainChecks full swept terrain queries */
public record StationaryGroundWork(long broadVisits, long pairChecks, long terrainChecks) {
    /** Starts a fresh cumulative proposal quota.
     * @return structural zero counters before any work */
    public static StationaryGroundWork empty() {
        return new StationaryGroundWork(0, 0, 0);
    }
}
