package fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.List;
import java.util.Objects;
import java.util.Optional;

/** Immutable engine-neutral rendering view of the native ground mesh and last Detour query. */
public record NavigationMeshDebugSnapshot(
        NavigationMeshQueryState queryState,
        NavigationPathExtractionFailure extractionFailure,
        WorldVector queryStart,
        WorldVector queryGoal,
        Optional<WorldVector> projectedStart,
        Optional<WorldVector> projectedGoal,
        long corridorPolygonCount,
        long generatedLinkCount,
        long generatedLinkCapacity,
        Optional<NavigationStreamingSnapshot> streaming,
        List<NavigationMeshTile> tiles,
        List<NavigationMeshPolygon> polygons,
        List<NavigationMeshLink> links) {
    public NavigationMeshDebugSnapshot {
        Objects.requireNonNull(queryState, "queryState");
        Objects.requireNonNull(extractionFailure, "extractionFailure");
        Objects.requireNonNull(queryStart, "queryStart");
        Objects.requireNonNull(queryGoal, "queryGoal");
        Objects.requireNonNull(projectedStart, "projectedStart");
        Objects.requireNonNull(projectedGoal, "projectedGoal");
        Objects.requireNonNull(streaming, "streaming");
        if (corridorPolygonCount < 0L || generatedLinkCount < 0L || generatedLinkCapacity < 0L) {
            throw new IllegalArgumentException("navigation mesh counts must be non-negative");
        }
        tiles = List.copyOf(Objects.requireNonNull(tiles, "tiles"));
        polygons = List.copyOf(Objects.requireNonNull(polygons, "polygons"));
        links = List.copyOf(Objects.requireNonNull(links, "links"));
    }

    /** Returns whether link generation consumed the configured safety budget. */
    public boolean generatedLinkLimitReached() {
        return generatedLinkCapacity > 0L && generatedLinkCount >= generatedLinkCapacity;
    }

    /** Returns the number of off-mesh connections Detour attached at both endpoints. */
    public long fullyAttachedLinkCount() {
        return links.stream().filter(NavigationMeshLink::fullyAttached).count();
    }

    /** Returns the number of stored candidates unusable because at least one endpoint is detached. */
    public long detachedLinkCount() {
        return links.stream()
                .filter(link -> link.attachmentKnown() && !link.fullyAttached())
                .count();
    }

    /** Returns the number of links produced by an older native library without attachment flags. */
    public long unknownAttachmentLinkCount() {
        return links.stream().filter(link -> !link.attachmentKnown()).count();
    }
}
