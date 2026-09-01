package fr.vriege.beyondthestar.platform.minecraft.contract;

/** Observable state of one Minecraft chunk in the navigation capture pipeline. */
public enum CaptureChunkState {
    PENDING,
    CAPTURING,
    CAPTURED,
    UNAVAILABLE
}
