package fr.vriege.beyondthestar.platform.minecraft.world;

import java.util.List;

/** Immutable batch of block changes captured from one client-thread observation. */
public record BlockDeltaBatch(long worldRevision, List<BlockChange> changes) {
    public BlockDeltaBatch {
        if (worldRevision < 0L) {
            throw new IllegalArgumentException("worldRevision must not be negative");
        }
        changes = List.copyOf(changes);
    }
}
