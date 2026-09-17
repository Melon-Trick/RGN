package fr.vriege.beyondthestar.navigation.world;

/** Native residency and cumulative load counters.
 * @param registeredChunks registrations
 * @param loadedChunks residents
 * @param loadedVolumes published volumes
 * @param estimatedLoadedBytes host byte estimates
 * @param loadCount successful loads
 * @param unloadCount unloads
 * @param failedLoadCount failed loads */
public record StreamingStats(
        long registeredChunks,
        long loadedChunks,
        long loadedVolumes,
        long estimatedLoadedBytes,
        long loadCount,
        long unloadCount,
        long failedLoadCount) {}
