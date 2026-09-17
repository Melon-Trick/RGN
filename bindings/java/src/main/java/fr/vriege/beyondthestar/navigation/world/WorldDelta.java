package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import java.util.List;
import java.util.Objects;

/** Ordered occupied-voxel update.
 * @param sequence nonzero ordering identity
 * @param chunk registered chunk
 * @param bounds replacement bounds
 * @param occupied local occupied cells */
public record WorldDelta(long sequence, long chunk, Bounds3 bounds, List<VoxelCoordinate> occupied) {
    /** Validates fields and retains immutable input values. */
    public WorldDelta {
        Objects.requireNonNull(bounds);
        occupied = List.copyOf(occupied);
        if (sequence == 0 || chunk == 0) throw new IllegalArgumentException("invalid delta");
    }
}
