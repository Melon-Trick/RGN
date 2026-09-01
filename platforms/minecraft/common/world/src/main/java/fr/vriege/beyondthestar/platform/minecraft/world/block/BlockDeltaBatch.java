package fr.vriege.beyondthestar.platform.minecraft.world.block;

import java.util.List;

public record BlockDeltaBatch(long worldRevision, List<BlockChange> changes) {
    public BlockDeltaBatch {
        if (worldRevision < 0L) {
            throw new IllegalArgumentException("worldRevision must not be negative");
        }
        changes = List.copyOf(changes);
    }
}
