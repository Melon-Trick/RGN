package fr.vriege.beyondthestar.platform.minecraft.world;

import java.util.Objects;

/** One semantic block-state replacement in a captured chunk delta. */
public record BlockChange(
    BlockCoordinate coordinate,
    BlockClassification before,
    BlockClassification after
) {
    public BlockChange {
        Objects.requireNonNull(coordinate, "coordinate");
        Objects.requireNonNull(before, "before");
        Objects.requireNonNull(after, "after");
    }
}
