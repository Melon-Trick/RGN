package fr.vriege.beyondthestar.platform.minecraft.event;

import fr.vriege.beyondthestar.platform.minecraft.contract.WorldCaptureChunk;
import java.util.List;
import java.util.Objects;

/** Snapshot of the chunks selected by the current navigation world capture. */
public record NavigationCaptureChunksEvent(long sequence, long requestId, List<WorldCaptureChunk> chunks)
        implements PlatformEvent {
    public NavigationCaptureChunksEvent {
        Objects.requireNonNull(chunks, "chunks");
        chunks = List.copyOf(chunks);
    }
}
