package fr.vriege.beyondthestar.navigation.world;
/** Native residency and cumulative publication counters.
 * @param registeredTiles native registeredTiles policy
 * @param loadedTiles native loadedTiles policy
 * @param loadedBytes native loadedBytes policy
 * @param loadCount native loadCount policy
 * @param unloadCount native unloadCount policy
 * @param rebuildCount native rebuildCount policy
 * @param failedBuildCount native failedBuildCount policy
 */
public record SurfaceStreamingStats(
        long registeredTiles,
        long loadedTiles,
        long loadedBytes,
        long loadCount,
        long unloadCount,
        long rebuildCount,
        long failedBuildCount) {}
