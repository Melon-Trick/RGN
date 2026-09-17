package fr.vriege.beyondthestar.navigation.world;

/** Supplies native chunks on demand. Called synchronously during streaming update; may perform I/O.
 * Complete the borrowed request once. Do not mutate or close the updating streaming system. */
@FunctionalInterface
public interface ChunkLoader {
    /** Loads a payload. Exceptions are retained and reported by update after native load accounting.
     * @param request callback-scoped completion target */
    void load(ChunkLoadRequest request);
}
