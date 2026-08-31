package fr.vriege.beyondthestar.platform.minecraft.fabric.render.hud;

/** Normalized progress indicator rendered inside a HUD panel. */
public record HudProgress(double value, int color) implements HudElement {
    public HudProgress {
        if (!Double.isFinite(value)) {
            throw new IllegalArgumentException("HUD progress must be finite");
        }
        value = Math.clamp(value, 0.0, 1.0);
    }
}
