package fr.vriege.beyondthestar.platform.minecraft.contract.capture;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;

/** Engine-neutral world bounds and state for one chunk selected by a navigation capture. */
public record WorldCaptureChunk(WorldVector minimum, WorldVector maximum, boolean routeChunk, CaptureChunkState state) {
    public WorldCaptureChunk {
        Objects.requireNonNull(minimum, "minimum");
        Objects.requireNonNull(maximum, "maximum");
        Objects.requireNonNull(state, "state");
        if (maximum.x() <= minimum.x() || maximum.y() <= minimum.y() || maximum.z() <= minimum.z()) {
            throw new IllegalArgumentException("capture chunk bounds must have positive extent");
        }
    }
}
