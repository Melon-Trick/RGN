package fr.vriege.rgn.navigation.coordination.guidance;

/** Native stationary visibility representation, independent of the search algorithm. */
public enum StationaryVisibilityPolicy {
    /** Historical materialized graph, including supported batch/device combinations. */
    MATERIALIZED,
    /** Certify candidate edges on demand, CPU reverse LPA/D* only; no fallback.
     * Can reduce geometric evaluations while consuming more search expansions.
     * Hypotheses use the memory ledger; the portal limit admits two directed
     * identities per certified unordered pair. */
    DEFERRED
}
