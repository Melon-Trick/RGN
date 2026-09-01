package fr.vriege.beyondthestar.platform.minecraft.contract.capture;

/** Observable state of one Minecraft chunk in the navigation capture pipeline. */
public enum CaptureChunkState {
    PENDING,
    CAPTURING,
    CAPTURED,
    UNAVAILABLE
}
