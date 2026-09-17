package fr.vriege.beyondthestar.navigation.world;

import java.util.Objects;

/** Chunk registration; callers own and close data returned from an archive.
 * @param id nonzero identity
 * @param estimatedBytes residency estimate
 * @param data native payload */
public record WorldChunk(long id, long estimatedBytes, NavigationChunk data) {
    /** Validates fields and retains immutable input values. */
    public WorldChunk {
        Objects.requireNonNull(data);
        if (id == 0 || estimatedBytes <= 0) throw new IllegalArgumentException("invalid chunk record");
    }
}
