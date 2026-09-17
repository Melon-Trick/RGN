package fr.vriege.beyondthestar.navigation.world;

/** Copied native counters.
 * @param volumesTouched native volumesTouched
 * @param voxelsChanged native voxelsChanged
 * @param hierarchyNodesTouched native hierarchyNodesTouched
 */
public record ChunkUpdateStats(long volumesTouched, long voxelsChanged, long hierarchyNodesTouched) {}
