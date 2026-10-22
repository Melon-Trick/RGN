package fr.vriege.rgn.navigation.coordination.guidance;

/** First witnessed closed conflict between requested initial spherical occupations.
 * Each index refers to the frozen member input when its fixed flag is false,
 * or to the fixed-body input otherwise. It remains a receipt of that snapshot,
 * even after live sources change; no source or publication authority is retained.
 * A tube conflict does not prove physical penetration or general MAPF infeasibility.
 * @param firstIndex first input index in its namespace
 * @param secondIndex second input index in its namespace
 * @param firstFixed whether the first index identifies a fixed observation
 * @param secondFixed whether the second index identifies a fixed observation
 */
public record StationaryCohortInitialConflict(
        long firstIndex, long secondIndex, boolean firstFixed, boolean secondFixed) {}
