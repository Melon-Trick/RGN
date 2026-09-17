package fr.vriege.beyondthestar.navigation.world;

/** Copied native counters.
 * @param deltasApplied native deltasApplied
 * @param volumesTouched native volumesTouched
 * @param voxelsChanged native voxelsChanged
 * @param hierarchyNodesTouched native hierarchyNodesTouched
 */
public record WorldDeltaStats(
        long deltasApplied, long volumesTouched, long voxelsChanged, long hierarchyNodesTouched) {}
