package fr.vriege.beyondthestar.navigation.world;

/**
 * Generation and volume count of an immutable navigation snapshot.
 *
 * @param generation monotonic source-world generation captured by this snapshot
 * @param volumeCount number of published volumes visible to queries
 */
public record SnapshotInfo(long generation, long volumeCount) {}
